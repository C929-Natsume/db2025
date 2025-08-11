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
#include "execution_common.h"

class DeleteExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                  // 表的元数据
    std::vector<ColMeta> cols_;
    std::vector<Condition> conds_; // delete的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<Rid> rids_;        // 需要删除的记录的位置
    std::string tab_name_;         // 表名称
    SmManager *sm_manager_;
    TransactionManager *txn_mgr_;

public:
    DeleteExecutor(SmManager *sm_manager,TransactionManager *txn_mgr,const std::string &tab_name, std::vector<Condition> conds,
                   std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        txn_mgr_ = txn_mgr;
        tab_name_ = tab_name;
        tab_ = sm_manager_->db_.get_table(tab_name);
        cols_ = tab_.cols;
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (rids_.empty())
            return nullptr; // 没有更多记录

        for (auto &rid : rids_)
        {
            // int tab_fd = fh_->GetFd();
            // // 添加行级排他锁
            // if (!txn_mgr_->get_lock_manager()->lock_exclusive_on_record(context_->txn_, rid, tab_fd)) 
            // {
            //     // 加锁失败，检查事务状态
            //     if (context_->txn_->get_state() == TransactionState::ABORTED) 
            //         return nullptr;
            //     // 如果事务未中止，说明锁管理器会让事务等待，然后继续执行
            // }
            // std::cout<<"UpdateExecutor: 行级锁加锁成功"<<std::endl;
            // bool match = true;
            // TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
            auto rec = fh_->get_record(rid, context_);
            // //防止之前加锁事务回滚导致的幻读 对元数据校验
            // for (const auto &cond : conds_)
            // {
            //     if (cond.lhs_col.tab_name != tab_name_)
            //         continue;

            //     const ColMeta *col = get_col(cols_, cond.lhs_col);
            //     if (!col)
            //     {
            //         continue;
            //     }

            //     char *col_data = rec->data + col->offset;
            //     size_t col_len = col->len;
            //     if (!compare_values(col->type, col_data, cond.rhs_val, cond.op, col_len))
            //     {
            //         match = false;
            //         break;
            //     }
            // }
            // if(!match)
            // {
            //     std::cout<<"deleteExecutor: 元数据校验不符 发生由事务回滚导致的幻读。"<<std::endl;
            //     continue;
            // }

            // //校验物理元组是否被删除
            // auto versionlink = txn_mgr_->GetVersionLink(rid);
            // if(versionlink.has_value())
            // {
            //     auto undo_log_optional = txn_mgr_->GetUndoLogOptional(versionlink->prev_);
            //     if(undo_log_optional.has_value())
            //     {
            //         auto undo_log = *undo_log_optional;
            //         if(undo_log.is_deleted_)
            //         {
            //             std::cout<<"deleteExecutor: 不允许重复删除。"<<std::endl;
            //             continue;
            //         }
            //     }
            // }

            // if(Is_Write_Write_Conflict(rid))
            //     throw WriteWriteConflictError();             
            // 创建删除操作的撤销日志
            UndoLog undo_log;
            undo_log.is_deleted_ = true;
            undo_log.tab_name_ = tab_name_;
            if (context_->txn_->get_state() != TransactionState::COMMITTED) 
            {
                undo_log.ts_ = 1000000000;  // 设置为最大值，表示事务未提交
            } 
            else 
            {
                undo_log.ts_ = context_->txn_->get_commit_ts();  // 如果已提交则使用提交时间
            }
            undo_log.modified_fields_.resize(tab_.cols.size(), true);
            undo_log.tuple_.resize(tab_.cols.size());

            // 填充旧记录的值到撤销日志
            for (size_t i = 0; i < tab_.cols.size(); ++i) 
            {
                auto& col = tab_.cols[i];
                Value val;
                val.type = col.type;
                switch (col.type) 
                {
                    case TYPE_INT:
                        val.int_val = *reinterpret_cast<int*>(rec->data + col.offset);
                        break;
                    case TYPE_FLOAT:
                        val.float_val = *reinterpret_cast<float*>(rec->data + col.offset);
                        break;
                    case TYPE_STRING:
                        val.str_val = std::string(rec->data + col.offset, col.len);
                        break;
                }
                val.raw = std::make_shared<RmRecord>(col.len);
                memcpy(val.raw->data, rec->data + col.offset, col.len);
                undo_log.tuple_[i] = val;
            }
                      
            // 获取当前记录的旧版本链接
            auto old_version_link = txn_mgr_->GetVersionLink(rid);
            
            // 设置新撤销日志的前一个版本链接
            undo_log.prev_version_ = old_version_link.has_value() ? old_version_link->prev_ : UndoLink{};

            // 将撤销日志添加到当前事务中
            auto undo_link = context_->txn_->AppendUndoLog(undo_log);

            // 更新事务中的撤销日志（添加前一个版本链接信息）
            context_->txn_->ModifyUndoLog(undo_link.prev_log_idx_, undo_log);
            
            // 创建新的版本链接
            VersionUndoLink new_version_link;
            new_version_link.prev_ = undo_link;
            new_version_link.in_progress_ = false;
            
            // 更新版本链接信息
            txn_mgr_->UpdateVersionLink(rid, new_version_link);

            for (auto &index : tab_.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_.name, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i = 0; i < index.cols.size(); i++)
                {
                    memcpy(key + offset, rec->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->delete_entry(key, context_->txn_);
            }
            // 删除记录
            // if (iscond())
            // {
            //     fh_->delete_record(rid, context_);
            // }
            // 添加到write_record
            // 复制被删除记录
            RmRecord rec_copy{rec->size};
            memcpy(rec_copy.data, rec->data, rec->size);
            auto write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name_, rid, rec_copy);
            // auto write_record = new WriteRecord(WType::DELETE_TUPLE, tab_name_, rid, *rec.get()); // error!!!
            context_->txn_->append_write_record(write_record);
            //  写日志
            DeleteLogRecord *delete_log = new DeleteLogRecord(context_->txn_->get_transaction_id(), context_->txn_->get_prev_lsn(), rec_copy, rid, tab_name_);
            context_->log_mgr_->add_log_to_buffer(delete_log);
            context_->txn_->set_prev_lsn(delete_log->lsn_);
            delete delete_log;
        }
        return nullptr;
    }

    bool iscond()
    {
        // 检查是否满足删除条件
        return true;
    }

    Rid &rid() override { return _abstract_rid; }

    bool Is_Write_Write_Conflict(Rid &rid)
    {
        auto version_link = txn_mgr_->GetVersionLink(rid);
        if (!version_link.has_value()) 
            return false;
        if(version_link->prev_.prev_txn_ == context_->txn_->get_transaction_id()) return false;
        auto undo_log_optional = txn_mgr_->GetUndoLogOptional(version_link->prev_);
        if (!undo_log_optional.has_value()) 
            return false;
        
        return IsWriteWriteConflict(undo_log_optional->ts_, context_->txn_);
    }

    const ColMeta *get_col(const std::vector<ColMeta> &rec_cols, const TabCol &target) const
    {
        for (const auto &col : rec_cols)
        {
            if (col.name == target.col_name && col.tab_name == target.tab_name)
                return &col;
        }
        return nullptr;
    }

    // 辅助函数：安全比较值
    bool compare_values(ColType type, char *col_data, const Value &val, CompOp op, size_t col_len) const
    {
        // 处理数值比较
        if (type != TYPE_STRING && val.type != TYPE_STRING)
        {
            if (type == TYPE_INT)
            {
                int col_val = *reinterpret_cast<int *>(col_data);
                if (val.type == TYPE_INT)
                {
                    int cond_val = val.int_val;
                    switch (op)
                    {
                    case OP_EQ:
                        return col_val == cond_val;
                    case OP_NE:
                        return col_val != cond_val;
                    case OP_LT:
                        return col_val < cond_val;
                    case OP_GT:
                        return col_val > cond_val;
                    case OP_LE:
                        return col_val <= cond_val;
                    case OP_GE:
                        return col_val >= cond_val;
                    default:
                        return false;
                    }
                }
                else if (val.type == TYPE_FLOAT)
                {
                    float cond_val = val.float_val;
                    switch (op)
                    {
                    case OP_EQ:
                        return col_val == cond_val;
                    case OP_NE:
                        return col_val != cond_val;
                    case OP_LT:
                        return col_val < cond_val;
                    case OP_GT:
                        return col_val > cond_val;
                    case OP_LE:
                        return col_val <= cond_val;
                    case OP_GE:
                        return col_val >= cond_val;
                    default:
                        return false;
                    }
                }
            }
            else if (type == TYPE_FLOAT)
            {
                float col_val = *reinterpret_cast<float *>(col_data);
                if (val.type == TYPE_INT)
                {
                    float cond_val = static_cast<float>(val.int_val);
                    switch (op)
                    {
                    case OP_EQ:
                        return col_val == cond_val;
                    case OP_NE:
                        return col_val != cond_val;
                    case OP_LT:
                        return col_val < cond_val;
                    case OP_GT:
                        return col_val > cond_val;
                    case OP_LE:
                        return col_val <= cond_val;
                    case OP_GE:
                        return col_val >= cond_val;
                    default:
                        return false;
                    }
                }
                else if (val.type == TYPE_FLOAT)
                {
                    float cond_val = val.float_val;
                    switch (op)
                    {
                    case OP_EQ:
                        return col_val == cond_val;
                    case OP_NE:
                        return col_val != cond_val;
                    case OP_LT:
                        return col_val < cond_val;
                    case OP_GT:
                        return col_val > cond_val;
                    case OP_LE:
                        return col_val <= cond_val;
                    case OP_GE:
                        return col_val >= cond_val;
                    default:
                        return false;
                    }
                }
            }
        }
        // 处理字符串比较
        else
        {

            std::string col_str(col_data, col_len);
            col_str.erase(col_str.find_last_not_of('\0') + 1); // 去除末尾的空字符

            // if (type == TYPE_STRING)
            // {
            //     col_str.resize(strlen(col_str.c_str()));
            // }
            // else if (type == TYPE_INT)
            // {
            //     col_str = std::to_string(*reinterpret_cast<int *>(col_data));
            // }
            // else if (type == TYPE_FLOAT)
            // {
            //     col_str = std::to_string(*reinterpret_cast<float *>(col_data));
            // }

            // 将值转换为字符串
            char *val_data = val.raw->data;
            // if (val.type == TYPE_STRING)
            // {
            //     val_str = val.str_val;
            // }
            // else if (val.type == TYPE_INT)
            // {
            //     val_str = std::to_string(val.int_val);
            // }
            // else if (val.type == TYPE_FLOAT)
            // {
            //     val_str = std::to_string(val.float_val);
            // }

            std::string val_str(val_data, val.raw->size);
            val_str.erase(val_str.find_last_not_of('\0') + 1); // 去除末尾的空字符

            int cmp = col_str.compare(val_str);
            switch (op)
            {
            case OP_EQ:
                return cmp == 0;
            case OP_NE:
                return cmp != 0;
            case OP_LT:
                return cmp < 0;
            case OP_GT:
                return cmp > 0;
            case OP_LE:
                return cmp <= 0;
            case OP_GE:
                return cmp >= 0;
            default:
                return false;
            }
        }
        return false;
    }
};