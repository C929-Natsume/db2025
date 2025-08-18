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

class SemiJoinExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> left_;  // 左儿子节点
    std::unique_ptr<AbstractExecutor> right_; // 右儿子节点
    size_t len_;                              // join后记录长度
    std::vector<ColMeta> cols_;               // join后的字段
    std::vector<Condition> fed_conds_;        // join条件
    bool isend_;                              // 结束标志
    size_t left_len_;                         // 左表记录长度
    bool skip_current_left_;                  // 是否跳过当前左表元组的剩余右表元组
    bool found_match_;                        // 标记当前左表元组是否已找到匹配
    bool right_end_;
    bool right_exist_;

    // 条件列缓存
    struct CondColInfo
    {
        const ColMeta *lhs_col;
        const ColMeta *rhs_col;
        bool is_rhs_val;
    };
    std::vector<CondColInfo> cond_cols_cache_;

public:
    SemiJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right,
                     std::vector<Condition> conds)
        : isend_(false), skip_current_left_(false), found_match_(false)
    {
        // 左表在前，右表在后
        left_ = std::move(left);
        right_ = std::move(right);
        left_len_ = left_->tupleLen(); // 保存左表长度

        len_ = left_len_ + right_->tupleLen();
        cols_ = left_->cols();
        auto right_cols = right_->cols();

        for (auto &col : right_cols)
        {
            col.offset += left_len_; // 使用左表长度作为偏移基准
        }

        cols_.insert(cols_.end(), right_cols.begin(), right_cols.end());
        fed_conds_ = std::move(conds);

        // 预计算条件列信息
        for (auto &cond : fed_conds_)
        {
            CondColInfo info;
            info.lhs_col = get_col(cols_, cond.lhs_col);
            if (!info.lhs_col)
            {
                throw ColumnNotFoundError(cond.lhs_col.tab_name + "." + cond.lhs_col.col_name);
            }

            info.is_rhs_val = cond.is_rhs_val;
            if (!cond.is_rhs_val)
            {
                info.rhs_col = get_col(cols_, cond.rhs_col);
                if (!info.rhs_col)
                {
                    throw ColumnNotFoundError(cond.rhs_col.tab_name + "." + cond.rhs_col.col_name);
                }
            }
            else
            {
                info.rhs_col = nullptr;
            }
            cond_cols_cache_.push_back(info);
        }
    }

    size_t tupleLen() const override { return len_; }
    const std::vector<ColMeta> &cols() const override { return cols_; }
    std::string getType() override { return "NestedLoopJoin"; }

    bool is_end() const override
    {
        return isend_;
    }

    void beginTuple() override
    {
        std::cout<<"开始反半连接"<<std::endl;
        left_->beginTuple();
        isend_ = left_->is_end();
        if (isend_)
        {
            return;
        }

        right_->beginTuple();
        skip_current_left_ = false;
        found_match_ = false;
        right_end_ = false;

        // 处理右表为空的情况
        if (right_->is_end())
        {
            right_exist_= false;
        }
        else right_exist_ = true;
    }

    void nextTuple() override
    {
        std::cout<<"开始寻找下一元组"<<std::endl;
        if (isend_)
            return;

        // 如果设置了跳过当前左表元组的标志
        if (skip_current_left_)
        {
            // 直接推进左表并重置右表
            left_->nextTuple();
            if (left_->is_end())
            {
                isend_ = true;
            }
            else
            {
                right_->beginTuple();
                found_match_ = false; // 重置匹配标志
            }
            skip_current_left_ = false;
            right_end_ = false;
            return;
        }

        while (true)
        {
            // 1. 尝试推进右表游标
            if (!right_->is_end())
            {
                right_->nextTuple();
                if (!right_->is_end())
                {
                    return; // 右表有下一个元组
                }
            }

            std::cout<<"上一次遍历元组已经是右表最后一个元组"<<std::endl;
            right_end_ = true;
            // 2. 右表已结束，推进左表游标
            left_->nextTuple();
            if (left_->is_end())
            {
                isend_ = true;
                return;
            }
            if(!right_exist_) return;

            // 3. 重置右表游标
            right_->beginTuple();
            found_match_ = false; // 重置匹配标志

            // 4. 检查右表是否有元组
            if (!right_->is_end())
            {
                return; // 右表有元组，返回新组合
            }
            // 右表为空，继续循环处理下一个左表元组
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        while (true)
        {
            if (isend_)
                return nullptr; // 遍历结束
            
            if(!right_exist_) 
            {
                auto rec= left_->Next();
                return rec;
            }
            // 获取当前左右记录
            auto lrec = left_->Next();
            auto rrec = right_->Next();
            if (!lrec || !rrec)
            {
                nextTuple(); // 推进游标
                continue;
            }

            // 拼接记录
            auto rec = std::make_unique<RmRecord>(len_);
            memcpy(rec->data, lrec->data, left_len_);
            memcpy(rec->data + left_len_, rrec->data, rrec->size);

            // 检查连接条件
            if (isconds(rec.get()))
            {
                if (!found_match_)
                {
                    std::cout<<"左侧元组与右侧元组匹配"<<std::endl;
                    found_match_ = true;       // 标记当前左表元组已找到匹配
                    skip_current_left_ = true; // 设置跳过标志
                    std::cout<<"此时right_end_:"<<right_end_<<"found_match_:"<<found_match_<<std::endl;
                    nextTuple();               // 推进到左表下一个元组
                }
            }
            
            // 条件不满足或已找到匹配，继续推进游标
            nextTuple();
            std::cout<<"此时right_end_:"<<right_end_<<"found_match_:"<<found_match_<<std::endl;
            if(right_end_&&!found_match_)
            {
                std::cout<<"右表遍历结束仍未匹配 满足结果"<<std::endl;
                right_end_= false;
                return rec;
            }
        }
    }

    // 使用预计算的列信息
    bool iscond(const Condition &cond, const CondColInfo &col_info, const RmRecord *rec)
    {
        char *lhs = rec->data + col_info.lhs_col->offset;
        char *rhs = nullptr;
        ColType rhs_type;

        if (cond.is_rhs_val)
        {
            rhs_type = cond.rhs_val.type;
            rhs = cond.rhs_val.raw->data;
        }
        else
        {
            rhs_type = col_info.rhs_col->type;
            rhs = rec->data + col_info.rhs_col->offset;
        }

        // 处理整数比较
        if (col_info.lhs_col->type == TYPE_INT && rhs_type == TYPE_INT)
        {
            int lhs_val = *reinterpret_cast<int *>(lhs);
            int rhs_val = *reinterpret_cast<int *>(rhs);

            switch (cond.op)
            {
            case OP_EQ:
                return lhs_val == rhs_val;
            case OP_NE:
                return lhs_val != rhs_val;
            case OP_LT:
                return lhs_val < rhs_val;
            case OP_GT:
                return lhs_val > rhs_val;
            case OP_LE:
                return lhs_val <= rhs_val;
            case OP_GE:
                return lhs_val >= rhs_val;
            default:
                return false;
            }
        }
        // 处理浮点数比较
        else if (col_info.lhs_col->type == TYPE_FLOAT && rhs_type == TYPE_FLOAT)
        {
            float lhs_val = *reinterpret_cast<float *>(lhs);
            float rhs_val = *reinterpret_cast<float *>(rhs);

            switch (cond.op)
            {
            case OP_EQ:
                return lhs_val == rhs_val;
            case OP_NE:
                return lhs_val != rhs_val;
            case OP_LT:
                return lhs_val < rhs_val;
            case OP_GT:
                return lhs_val > rhs_val;
            case OP_LE:
                return lhs_val <= rhs_val;
            case OP_GE:
                return lhs_val >= rhs_val;
            default:
                return false;
            }
        }
        // 处理混合类型比较
        else if ((col_info.lhs_col->type == TYPE_INT && rhs_type == TYPE_FLOAT) ||
                 (col_info.lhs_col->type == TYPE_FLOAT && rhs_type == TYPE_INT))
        {
            float lhs_val = (col_info.lhs_col->type == TYPE_INT) ? static_cast<float>(*reinterpret_cast<int *>(lhs)) : *reinterpret_cast<float *>(lhs);

            float rhs_val = (rhs_type == TYPE_INT) ? static_cast<float>(*reinterpret_cast<int *>(rhs)) : *reinterpret_cast<float *>(rhs);

            switch (cond.op)
            {
            case OP_EQ:
                return lhs_val == rhs_val;
            case OP_NE:
                return lhs_val != rhs_val;
            case OP_LT:
                return lhs_val < rhs_val;
            case OP_GT:
                return lhs_val > rhs_val;
            case OP_LE:
                return lhs_val <= rhs_val;
            case OP_GE:
                return lhs_val >= rhs_val;
            default:
                return false;
            }
        }
        // 处理字符串比较
        else if (col_info.lhs_col->type == TYPE_STRING || rhs_type == TYPE_STRING)
        {
            // 处理左侧字符串
            std::string lhs_str(lhs, col_info.lhs_col->len);
            // 移除尾部空格
            lhs_str.erase(lhs_str.find_last_not_of(' ') + 1);

            // 处理右侧值
            std::string rhs_str;
            if (cond.is_rhs_val)
            {
                // 对于右侧值，使用原始长度
                rhs_str = std::string(rhs, cond.rhs_val.raw->size);
            }
            else
            {
                rhs_str = std::string(rhs, col_info.rhs_col->len);
            }
            // 移除尾部空格
            rhs_str.erase(rhs_str.find_last_not_of(' ') + 1);

            int cmp = lhs_str.compare(rhs_str);

            if (cond.op == OP_EQ)
                return cmp == 0;
            if (cond.op == OP_NE)
                return cmp != 0;
            if (cond.op == OP_LT)
                return cmp < 0;
            if (cond.op == OP_GT)
                return cmp > 0;
            if (cond.op == OP_LE)
                return cmp <= 0;
            if (cond.op == OP_GE)
                return cmp >= 0;
        }

        throw IncompatibleTypeError(coltype2str(col_info.lhs_col->type), coltype2str(rhs_type));
    }

    bool isconds(const RmRecord *rec)
    {
        for (size_t i = 0; i < fed_conds_.size(); i++)
        {
            if (!iscond(fed_conds_[i], cond_cols_cache_[i], rec))
            {
                return false;
            }
        }
        return true;
    }

    // 列查找函数
    const ColMeta *get_col(const std::vector<ColMeta> &rec_cols, const TabCol &target) const
    {
        for (const auto &col : rec_cols)
        {
            if (col.name == target.col_name && col.tab_name == target.tab_name)
                return &col;
        }
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }

private:
    // 获取下一个有效记录
    void fetchNextValidRecord()
    {
        // 在beginTuple中预取
    }
};