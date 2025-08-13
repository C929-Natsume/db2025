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
#include "execution_common.h"
#include "index/ix.h"
#include "system/sm.h"
#include <algorithm>
#include <iostream>

class SeqScanExecutor : public AbstractExecutor
{
private:
    TabMeta tab_; 
    std::string tab_name_;         // 表的名称
    std::vector<Condition> conds_; // scan的条件
    RmFileHandle *fh_;             // 表的数据文件句柄
    std::vector<ColMeta> cols_;    // scan后生成的记录的字段
    size_t len_;                   // scan后生成的每条记录的长度
    bool isend_;                   // 专用结束标志
    bool need_lock_;
    Rid rid_;
    std::unique_ptr<RmScan> scan_; // table_iterator

    SmManager *sm_manager_;
    TransactionManager *txn_mgr_;

    // MVCC查找可见版本的记录
    std::unique_ptr<RmRecord> get_visible_record(const Rid &rid, Transaction *txn)
    {

        std::cout<<"进入MVCC查找可见版本"<<std::endl;
        std::cout<<rid.page_no<<" "<<rid.slot_no<<std::endl;
        auto record = fh_->get_record(rid, context_);
        auto record_meta = sm_manager_->db_.get_tuple_meta(rid);
        std::cout<<"第"<<rid.page_no<<"页第"<<rid.slot_no<<"槽位的记录元数据为"<<record_meta.ts_<<" "<<record_meta.is_deleted_<<" "<<record_meta.is_inserting_<<std::endl;

        if(record_meta.is_inserting_&& record_meta.ts_-TXN_START_ID!=txn->get_transaction_id()) return nullptr;
        // 检查可见性
        if ((record_meta.ts_ <= txn->get_read_ts()||record_meta.ts_-TXN_START_ID==txn->get_transaction_id()) && !record_meta.is_deleted_)
        {
            std::cout<<"元组最新版本可见 直接使用"<<std::endl;
            return record;
        }      

        // 如果记录被逻辑删除，查找历史版本
        if (record_meta.is_deleted_) {
            std::cout<<"记录已被逻辑删除，查找历史版本"<<std::endl;
        }  

        auto version_link = txn_mgr_->GetVersionLink(rid);

        // 如果没有版本链接，由于最新版本也不可见 返回空
        if (!version_link.has_value()) 
        {
            std::cout<<"无历史版本且最新版本不可见 为其他事务新插入元组"<<std::endl;
            return nullptr; 
        }
        
        // 沿着版本链查找可见的版本
        auto current_link = version_link->prev_;
        std::vector<UndoLog> undo_logs; // 收集所有遍历过的撤销日志
        while (current_link.IsValid()) 
        {
            // std::cout<<"进入版本链查找可见版本"<<std::endl;      
            // 获取版本对应的撤销日志
            auto undo_log_optional = txn_mgr_->GetUndoLogOptional(current_link);
            
            // 如果找不到撤销日志，跳出循环
            if (!undo_log_optional.has_value()) 
                break;
            
            auto undo_log = *undo_log_optional;
            std::cout<<"该版本对应的提交时间为："<<undo_log.ts_<<std::endl;
            std::cout<<"该版本对应的修改事务为："<<current_link.prev_txn_<<std::endl;
            // 检查该版本是否对当前事务可见
            if ((undo_log.ts_!=INVALID_TS&&undo_log.ts_ <= txn->get_read_ts())|| current_link.prev_txn_ == txn->get_transaction_id()) 
            {
                std::cout<<"该版本对当前事务可见"<<std::endl;
                // 收集从最新版本到可见版本的所有撤销日志（按时间从新到旧排列）
                std::vector<UndoLog> visible_undo_logs;
                auto collect_link = version_link->prev_;
                while (collect_link.IsValid() && collect_link != current_link) 
                {
                    auto collect_undo_log_optional = txn_mgr_->GetUndoLogOptional(collect_link);
                    if (!collect_undo_log_optional.has_value()) 
                        break;
                    
                    visible_undo_logs.push_back(*collect_undo_log_optional);
                    collect_link = collect_undo_log_optional->prev_version_;
                }
                
                // undo_logs.push_back(undo_log);
                // 从撤销日志中恢复记录数据
                // 使用ReconstructTuple函数重构记录
                if (!record)   
                    return nullptr;
   
                auto reconstructed_record = ReconstructTuple(&tab_, *record, record_meta, visible_undo_logs);
                if (!reconstructed_record.has_value()) 
                    return nullptr;        
                
                auto result_record = std::make_unique<RmRecord>(reconstructed_record->size);
                memcpy(result_record->data, reconstructed_record->data, reconstructed_record->size);
                return result_record;
            }
            // 收集当前遍历的撤销日志
            undo_logs.push_back(undo_log);
            // 移动到下一个版本
            current_link = undo_log.prev_version_;
        }
        // 修改：如果遍历完整个版本链都没有找到可见版本，则使用收集到的所有撤销日志重构原始记录
        // 原始记录在没有可见的历史版本时应该是可见的（除非物理元组都删除了）
        if (record) 
        {
            std::cout<<"版本链遍历完成未找到可见版本，使用所有撤销日志重构原始记录"<<std::endl;
            auto reconstructed_record = ReconstructTuple(&tab_, *record, record_meta, undo_logs);
            if (reconstructed_record.has_value()) 
            {
                auto result_record = std::make_unique<RmRecord>(reconstructed_record->size);
                memcpy(result_record->data, reconstructed_record->data, reconstructed_record->size);
                return result_record;
            }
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

public:
    SeqScanExecutor(SmManager *sm_manager,TransactionManager *txn_mgr,std::string tab_name, std::vector<Condition> conds, Context *context,bool need_lock)
        : isend_(false)
    {
        sm_manager_ = sm_manager;
        txn_mgr_ = txn_mgr;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        tab_ = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab_.cols;
        len_ = cols_.back().offset + cols_.back().len;
        need_lock_= need_lock;
        context_ = context;
        scan_ = std::make_unique<RmScan>(fh_);
    }

    std::string getType() override { return "SeqScanExecutor"; }

    size_t tupleLen() const override { return len_; }

    bool is_end() const override { return isend_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    void beginTuple() override
    {
        // std::cout << "start seq_scan beginTuple" << std::endl;
        // // 添加表级排他锁
        // int tab_fd = fh_->GetFd();
        // if(!txn_mgr_->get_lock_manager()->lock_IS_on_table(context_->txn_, tab_fd))
        // {
        //     if (context_->txn_->get_state() == TransactionState::ABORTED) {
        //         isend_ = true;
        //         return;
        //     } 
        // }
        // std::cout<<"表级意向共享锁加锁成功"<<std::endl;
        scan_ = std::make_unique<RmScan>(fh_);
        isend_ = scan_->is_end();
        if (!isend_)
        {
            nextTuple();
        }
    }

    void nextTuple() override
    {
        // std::cout << "start seq_scan nextTuple" << std::endl;
        if (isend_)
            return;

        bool find = false;
        while (!scan_->is_end())
        {

            Rid current_rid = scan_->rid();
            // MVCC可见性检查
            auto rec = get_visible_record(current_rid, context_->txn_);      
            if (!rec) 
            {
                scan_->next();
                continue;
            }    
            bool match = true;

            for (const auto &cond : conds_)
            {
                if (cond.lhs_col.tab_name != tab_name_)
                    continue;

                const ColMeta *col = get_col(cols_, cond.lhs_col);
                if (!col)
                {
                    continue;
                }

                char *col_data = rec->data + col->offset;
                size_t col_len = col->len;
                if (!compare_values(col->type, col_data, cond.rhs_val, cond.op, col_len))
                {
                    match = false;
                    break;
                }
            }

            if (match)
            {
                _abstract_rid = current_rid;
                scan_->next();
                find = true;
                break;
            }
            scan_->next();
        }
        
        if (!find)
        {
            isend_ = true;
        }
            // // 添加表级排他锁
            // int tab_fd = fh_->GetFd();
            // if(!txn_mgr_->get_lock_manager()->lock_shared_on_table(context_->txn_, tab_fd))
            // {
            //     if (context_->txn_->get_state() == TransactionState::ABORTED) 
            //     {
            //         isend_ = true;
            //         return;
            //     } 
            // }
            // std::cout<<"表级共享锁加锁成功"<<std::endl;

        // std::cout<<"end seq_scan nexttuple"<<std::endl;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // std::cout<<"start seq_scan next"<<std::endl;
        if (isend_)
            return nullptr;
        auto rec = get_visible_record(_abstract_rid, context_->txn_);
        if(!rec) return nullptr;
        return rec;
        // std::cout<<"end seq_scan next"<<std::endl;
    }

    Rid &rid() override { return _abstract_rid; }

private:
    // 辅助函数：查找列元数据
    const ColMeta *get_col(const std::vector<ColMeta> &rec_cols, const TabCol &target) const
    {
        for (const auto &col : rec_cols)
        {
            if (col.name == target.col_name && col.tab_name == target.tab_name)
                return &col;
        }
        return nullptr;
    }
};