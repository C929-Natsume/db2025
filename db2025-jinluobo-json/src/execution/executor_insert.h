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
         
        std::cout<<"tabindexes.size:"<<tab_.indexes.size()<<std::endl;
        // // 检查索引
        // for (auto &index : tab_.indexes)
        // {
        //     auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name_, index.cols)).get();
        //     char key[index.col_tot_len];
        //     int offset = 0;
        //     for (int j = 0; j < index.col_num; j++)
        //     {
        //         memcpy(key + offset, rec.data + index.cols[j].offset, index.cols[j].len);
        //         offset += index.cols[j].len;
        //     }
        //     if (!ih->unique_check(key, context_->txn_))
        //         throw UniqueCheckError();
        // }

        // Insert into record file
        std::cout << "ready to insert into record file" << std::endl;
        rid_ = fh_->insert_record(rec.data, context_);
        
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

            try 
            {
                ih->insert_entry(key, rid_, context_->txn_,true);
            } 
            catch (IndexEntryExistsError& e) 
            {
                fh_->delete_record(rid_, context_);
                context_->txn_->set_state(TransactionState::ABORTED);
                throw TransactionAbortException(context_->txn_->get_transaction_id(),
                                                AbortReason::UNIQUE_CHECK);
            }
            delete[] key;
        }

        // 初始化新插入记录的TupleMeta
        TupleMeta inserted_record_meta;
        inserted_record_meta.ts_ = TXN_START_ID + context_->txn_->get_transaction_id(); // 设置为事务ID
        inserted_record_meta.is_deleted_ = false; // 新插入的记录未被删除
        inserted_record_meta.is_inserting_ = true;
        sm_manager_->db_.SetTupleMeta(rid_, inserted_record_meta);


        // 更新版本链接信息
        txn_mgr_->UpdateVersionLink(rid_, std::nullopt);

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