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
#include <algorithm>
#include <iostream>

class SeqScanExecutor : public AbstractExecutor
{
private:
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

    // MVCC可见性判断
    bool is_visible(const Rid &rid, Transaction *txn) 
    {
        std::cout<<"进入可见性检查"<<std::endl;
        // 获取当前记录的版本链接
        auto version_link = txn_mgr_->GetVersionLink(rid);
        
        // 如果没有版本链接，说明是最新版本，对所有事务可见
        if (!version_link.has_value()) 
            return true;
        
        // 如果是正在插入的记录，只有插入该记录的事务能看到
        if (version_link->in_progress_) 
        {
            auto undo_link = version_link->prev_;
            if (undo_link.IsValid() && undo_link.prev_txn_ == txn->get_transaction_id()) 
                return true;
            return false;
        }
        
        // 获取该记录的最新提交时间戳
        auto undo_log_optional = txn_mgr_->GetUndoLogOptional(version_link->prev_);
        if (!undo_log_optional.has_value()) 
            // 如果没有找到撤销日志，认为可见
            return true;
        if(undo_log_optional->is_deleted_)
            return false;
        timestamp_t commit_ts = undo_log_optional->ts_;
        std::cout<<"该记录最新提交时间戳为："<<commit_ts<<std::endl;
        // 判断可见性：
        // 1. 如果记录的提交时间戳小于等于当前事务的读时间戳，则可见
        // 2. 如果记录是由当前事务自己修改的，则可见
        std::cout<<"当前事务的读时间戳为："<<txn->get_read_ts()<<std::endl;
        std::cout<<"当前事务编号为:"<<txn->get_transaction_id()<<std::endl;
        std::cout<<"该记录的修改事务为："<<version_link->prev_.prev_txn_<<std::endl;
        if (commit_ts <= txn->get_read_ts() || version_link->prev_.prev_txn_ == txn->get_transaction_id()) 
            return true;
        std::cout<<"该记录不可见"<<std::endl;
        return false;
    }

    // MVCC查找可见版本的记录
    std::unique_ptr<RmRecord> get_visible_record(const Rid &rid, Transaction *txn)
    {
        // 首先检查最新版本是否可见
        if (is_visible(rid, txn)) 
            return fh_->get_record(rid, context_);
        

        std::cout<<"进入MVCC查找可见版本"<<std::endl;
        // 如果最新版本不可见，沿着版本链查找可见的版本
        auto version_link = txn_mgr_->GetVersionLink(rid);
        
        // 如果没有版本链接，返回最新版本
        if (!version_link.has_value()) 
            return fh_->get_record(rid, context_);
        
        // 沿着版本链查找可见的版本
        auto current_link = version_link->prev_;
        while (current_link.IsValid()) 
        {
            std::cout<<"进入版本链查找可见版本"<<std::endl;
            // 获取版本对应的撤销日志
            auto undo_log_optional = txn_mgr_->GetUndoLogOptional(current_link);
            
            // 如果找不到撤销日志，跳出循环
            if (!undo_log_optional.has_value()) 
                break;
            
            auto undo_log = *undo_log_optional;
            std::cout<<"该版本对应的提交时间为："<<undo_log.ts_<<std::endl;
            std::cout<<"该版本对应的修改事务为："<<current_link.prev_txn_<<std::endl;
            // 检查该版本是否对当前事务可见
            if (undo_log.ts_ <= txn->get_read_ts()|| current_link.prev_txn_ == txn->get_transaction_id()) 
            {
                std::cout<<"该版本对当前事务可见"<<std::endl;
                // 构造该版本的记录
                auto record = std::make_unique<RmRecord>(len_);
                
                // 如果是删除标记，返回空指针表示记录不存在
                if (undo_log.is_deleted_) 
                    return nullptr;
                
                // 从撤销日志中恢复记录数据
                size_t offset = 0;
                for (size_t i = 0; i < cols_.size(); ++i) 
                {
                    const auto& col = cols_[i];
                    if (undo_log.modified_fields_[i]) 
                    {
                        // 使用撤销日志中的值
                        const auto& value = undo_log.tuple_[i];
                        memcpy(record->data + col.offset, value.raw->data, col.len);
                    } 
                    else 
                    {
                        // 使用当前记录中的值
                        auto current_record = fh_->get_record(rid, context_);
                        if (current_record) 
                            memcpy(record->data + col.offset, current_record->data + col.offset, col.len);
                    }
                    offset += col.len;
                }
                
                return record;
            }
            
            // 移动到下一个版本
            current_link = undo_log.prev_version_;
        }
        
        // 如果找不到可见版本，返回空指针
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
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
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
        if(!need_lock_)
        {
            while (!scan_->is_end())
            {

                Rid current_rid = scan_->rid();
            // // 添加行级共享锁
            // int tab_fd = fh_->GetFd();
            // if(!txn_mgr_->get_lock_manager()->lock_shared_on_record(context_->txn_, current_rid, tab_fd))
            // {
            //     // 加锁失败，检查事务状态
            //     if (context_->txn_->get_state() == TransactionState::ABORTED) {
            //         isend_ = true;
            //         return;
            //     }
            //     // 如果事务未中止，说明锁管理器会让事务等待，然后继续处理
            //     // 但由于锁管理器已经实现了等待，这里应该不会出现锁未获取但事务未中止的情况
            //     // 如果仍然出现，我们继续尝试下一个记录
            //     scan_->next();
            //     continue;
            // }
            // std::cout<<"行级共享锁加锁成功"<<std::endl;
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
        }
        else
        {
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
            while (!scan_->is_end())
            {

                Rid current_rid = scan_->rid();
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
        }
        // std::cout<<"end seq_scan nexttuple"<<std::endl;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // std::cout<<"start seq_scan next"<<std::endl;
        if (isend_)
            return nullptr;
        if(!need_lock_)
        {
            auto rec = get_visible_record(_abstract_rid, context_->txn_);
            if(!rec) return nullptr;
            return rec;
        }
        else 
        {
            auto rec = get_visible_record(_abstract_rid, context_->txn_);
            if(!rec) return nullptr;
            return rec;
        } 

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