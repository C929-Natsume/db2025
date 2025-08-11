/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"

class InsertExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;               // 表的元数据
    std::vector<Value> values_; // 需要插入的数据
    RmFileHandle *fh_;          // 表的数据文件句柄
    std::string tab_name_;      // 表名称
    Rid rid_;                   // 插入的位置，由于系统默认插入时不指定位置，因此当前rid_在插入后才赋值
    SmManager *sm_manager_;
    TransactionManager *txn_mgr_;

public:
    InsertExecutor(SmManager *sm_manager,TransactionManager *txn_manager,const std::string &tab_name, std::vector<Value> values, Context *context)
    {
        sm_manager_ = sm_manager;
        txn_mgr_ = txn_manager;
        tab_ = sm_manager_->db_.get_table(tab_name);
        values_ = values;
        tab_name_ = tab_name;
        if (values.size() != tab_.cols.size())
        {
            throw InvalidValueCountError();
        }
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        context_ = context;
    };

    std::unique_ptr<RmRecord> Next() override
    {
        // Make record buffer
        std::cout << "insert Next" << std::endl;
        RmRecord rec(fh_->get_file_hdr().record_size);
        for (size_t i = 0; i < values_.size(); i++)
        {
            auto &col = tab_.cols[i];
            auto &val = values_[i];
            if (col.type != val.type)
            {
                if (val.type == TYPE_INT && col.type == TYPE_FLOAT)
                {
                    val.type = TYPE_FLOAT;
                    val.float_val = val.int_val;
                }
                else
                    throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
            }
            val.init_raw(col.len);
            memcpy(rec.data + col.offset, val.raw->data, col.len);
        }

        // // 添加表级排他锁
        // int tab_fd = fh_->GetFd();
        // if (!txn_mgr_->get_lock_manager()->lock_exclusive_on_table(context_->txn_, tab_fd)) 
        // {
        //     // 加锁失败，检查事务状态
        //     if (context_->txn_->get_state() == TransactionState::ABORTED) {
        //         // 事务被中止，抛出异常
        //         throw TransactionAbortException(context_->txn_->get_transaction_id(), AbortReason::DEADLOCK_PREVENTION);
        //     }
        //     // 如果事务未中止，说明锁管理器会让事务等待，然后继续执行
        // }

        // 检查索引
        for (auto &index : tab_.indexes)
        {
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            char key[index.col_tot_len];
            int offset = 0;
            for (int j = 0; j < index.col_num; j++)
            {
                memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
                offset += index.cols[j].len;
            }
            if (!ih->unique_check(key, context_->txn_))
                throw UniqueCheckError();
        }

        // Insert into record file
        std::cout << "ready to insert into record file" << std::endl;
        rid_ = fh_->insert_record(rec.data, context_);
        
        // 为MVCC创建初始版本链接
        UndoLog undo_log;
        undo_log.is_deleted_ = false;  // 不是删除操作
        undo_log.tab_name_ = tab_name_;
        if (context_->txn_->get_state() != TransactionState::COMMITTED) 
        {
            undo_log.ts_ = 1000000000;  // 设置为最大值，表示事务未提交
        } 
        else 
        {
            undo_log.ts_ = context_->txn_->get_commit_ts();  // 如果已提交则使用提交时间
        }
        undo_log.tuple_test_ = new RmRecord(rec);  // 保存插入的记录
        undo_log.modified_fields_.resize(tab_.cols.size(), true);  // 所有字段都被"修改"（初始化）
        undo_log.tuple_.resize(tab_.cols.size());
        
        // 记录所有字段的值
        for (size_t i = 0; i < tab_.cols.size(); ++i) 
        {
            const auto& col = tab_.cols[i];
            Value val;
            val.type = col.type;
            switch (col.type) {
                case TYPE_INT:
                    val.int_val = *reinterpret_cast<int*>(rec.data + col.offset);
                    break;
                case TYPE_FLOAT:
                    val.float_val = *reinterpret_cast<float*>(rec.data + col.offset);
                    break;
                case TYPE_STRING:
                    val.str_val = std::string(rec.data + col.offset, col.len);
                    break;
            }
            val.raw = std::make_shared<RmRecord>(col.len);
            memcpy(val.raw->data, rec.data + col.offset, col.len);
            undo_log.tuple_[i] = val;
        }
        
        // 将撤销日志添加到当前事务中
        auto undo_link = context_->txn_->AppendUndoLog(undo_log);
        std::cout<<"undolink.txn_id:"<<undo_link.prev_txn_<<" undolink.prev_log_idx_: "<<undo_link.prev_log_idx_<<std::endl;
        // 创建版本链接
        VersionUndoLink version_link;
        version_link.prev_ = undo_link;
        version_link.in_progress_ = false;  // 插入已完成
        
        // 更新版本链接信息
        txn_mgr_->UpdateVersionLink(rid_, version_link);

        // Insert into index
        for (size_t i = 0; i < tab_.indexes.size(); ++i)
        {
            auto &index = tab_.indexes[i];
            auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
            char *key = new char[index.col_tot_len];
            int offset = 0;
            for (size_t i = 0; i < index.col_num; ++i)
            {
                memcpy(key + offset, rec.data + index.cols[i].offset, index.cols[i].len);
                offset += index.cols[i].len;
            }
            ih->insert_entry(key, rid_, context_->txn_);
            delete[] key;
        }

        // 添加到write_record
        auto write_record = new WriteRecord(WType::INSERT_TUPLE, tab_name_, rid_);
        context_->txn_->append_write_record(write_record);
        // 写日志
        InsertLogRecord *insert_log = new InsertLogRecord(context_->txn_->get_transaction_id(), context_->txn_->get_prev_lsn(), rec, rid_, tab_name_);
        context_->log_mgr_->add_log_to_buffer(insert_log);
        context_->txn_->set_prev_lsn(insert_log->lsn_);
        delete insert_log;

        return nullptr;
    }
    Rid &rid() override { return rid_; }
};