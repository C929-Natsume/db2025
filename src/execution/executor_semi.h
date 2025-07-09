// /* Copyright (c) 2023 Renmin University of China
// RMDB is licensed under Mulan PSL v2.
// You can use this software according to the terms and conditions of the Mulan PSL v2.
// You may obtain a copy of Mulan PSL v2 at:
//         http://license.coscl.org.cn/MulanPSL2
// THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
// EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
// MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
// See the Mulan PSL v2 for more details. */

// #pragma once
// #include "execution_defs.h"
// #include "execution_manager.h"
// #include "executor_abstract.h"
// #include "index/ix.h"
// #include "system/sm.h"
// #include <algorithm>
// #include <iostream>

// class SemiJoinExecutor : public AbstractExecutor
// {
// private:
//     std::unique_ptr<AbstractExecutor> left_;  // 左儿子节点
//     std::unique_ptr<AbstractExecutor> right_; // 右儿子节点
//     size_t len_;                              // join后记录长度
//     std::vector<ColMeta> cols_;               // join后的用于条件判断字段
//     std::vector<ColMeta> all_cols_;           // join后的字段
//     std::vector<Condition> fed_conds_;        // join条件
//     bool isend_;                              // 结束标志
//     size_t left_len_;                         // 左表记录长度

//     // 条件列缓存
//     struct CondColInfo
//     {
//         const ColMeta *lhs_col;
//         const ColMeta *rhs_col;
//         bool is_rhs_val;
//     };
//     std::vector<CondColInfo> cond_cols_cache_;

// public:
//     SemiJoinExecutor(std::unique_ptr<AbstractExecutor> left, std::unique_ptr<AbstractExecutor> right,
//                      std::vector<Condition> conds)
//         : isend_(false)
//     {
//         // 左表在前，右表在后
//         left_ = std::move(right);
//         right_ = std::move(left);
//         left_len_ = left_->tupleLen();

//         len_ = left_len_;
//         all_cols_ = left_->cols();

//         cols_ = left_->cols();
//         auto right_cols = right_->cols();
//         for (auto &col : right_cols)
//         {
//             col.offset += left_len_; // 使用左表长度作为偏移基准
//         }
//         cols_.insert(cols_.end(), right_cols.begin(), right_cols.end());

//         fed_conds_ = std::move(conds);

//         // 预计算条件列信息
//         for (auto &cond : fed_conds_)
//         {
//             CondColInfo info;
//             info.lhs_col = get_col(cols_, cond.lhs_col);
//             if (!info.lhs_col)
//             {
//                 throw ColumnNotFoundError(cond.lhs_col.tab_name + "." + cond.lhs_col.col_name);
//             }

//             info.is_rhs_val = cond.is_rhs_val;
//             if (!cond.is_rhs_val)
//             {
//                 info.rhs_col = get_col(cols_, cond.rhs_col);
//                 if (!info.rhs_col)
//                 {
//                     throw ColumnNotFoundError(cond.rhs_col.tab_name + "." + cond.rhs_col.col_name);
//                 }
//             }
//             else
//             {
//                 info.rhs_col = nullptr;
//             }
//             cond_cols_cache_.push_back(info);
//         }
//     }

//     size_t tupleLen() const override { return len_; }
//     const std::vector<ColMeta> &cols() const override { return all_cols_; }
//     std::string getType() override { return "SemiJoin"; }

//     bool is_end() const override
//     {
//         return isend_;
//     }

//     void beginTuple() override
//     {
//         left_->beginTuple();
//         isend_ = left_->is_end();
//         if (isend_)
//         {
//             return;
//         }

//         right_->beginTuple();

//         // 处理右表为空的情况
//         if (right_->is_end())
//         {
//             nextTuple();
//         }
//         else
//         {
//             // 预取第一条记录
//             fetchNextValidRecord();
//         }
//     }

//     void nextTuple() override
//     {
//         if (isend_)
//             return;

//         while (true)
//         {
//             // 1. 处理当前左表对应的右表元组
//             if (!right_->is_end())
//             {
//                 right_->nextTuple();
//                 if (!right_->is_end())
//                 {
//                     return; // 有效组合
//                 }
//             }

//             // 2. 移动到下一个左表元组
//             left_->nextTuple();
//             if (left_->is_end())
//             {
//                 if (right_->is_end())
//                 {
//                     // 如果右表也结束，设置结束标志
//                     isend_ = true;
//                 }
//                 return;
//             }

//             // 3. 为新左表元组重置右表
//             right_->beginTuple();

//             // 4. 如果右表非空，立即返回第一个组合
//             if (!right_->is_end())
//             {
//                 return;
//             }
//             // 否则，右表为空，继续循环处理下一个左表元组
//         }
//     }

//     // std::unique_ptr<RmRecord> Next() override
//     // {
//     //     while (true)
//     //     {
//     //         if (isend_)
//     //             return nullptr; // 遍历结束

//     //         // 1. 获取当前左右记录
//     //         auto lrec = left_->Next();
//     //         auto rrec = right_->Next();
//     //         if (!lrec || !rrec)
//     //         {
//     //             nextTuple(); // 推进游标
//     //             continue;
//     //         }

//     //         // 2. 记录并检查条件
//     //         auto rec = std::make_unique<RmRecord>(len_);
//     //         memcpy(rec->data, lrec->data, left_len_);

//     //         if (isconds(rec.get()))
//     //         {
//     //             if (lrec != left_)
//     //                 return rec; // 找到满足条件的记录
//     //         }

//     //         nextTuple(); // 移动到下一个组合
//     //     }
//     // }

//     std::unique_ptr<RmRecord> Next() override
//     {
//         while (!isend_)
//         {
//             if (right_ == nullptr || left_ == nullptr)
//             {
//                 isend_ = true;
//                 return nullptr;
//             }

//             // 如果当前右表扫描已结束，移动到左表下一条记录，并重置右表
//             if (right_->is_end())
//             {
//                 left_->nextTuple();
//                 if (left_->is_end())
//                 {
//                     isend_ = true;
//                     return nullptr;
//                 }
//                 right_->beginTuple(); // 重置右表扫描
//             }

//             auto lrec = left_->Next();
//             if (!lrec)
//             {
//                 isend_ = true;
//                 return nullptr;
//             }

//             // 对应当前左记录，遍历右表，查找匹配记录
//             while (!right_->is_end())
//             {
//                 auto rrec = right_->Next();
//                 if (!rrec)
//                 {
//                     right_->nextTuple();
//                     continue;
//                 }

//                 // 拼接左右记录用于判断条件
//                 size_t join_len = left_->tupleLen() + right_->tupleLen();
//                 auto join_rec = std::make_unique<RmRecord>(join_len);
//                 memcpy(join_rec->data, lrec->data, left_->tupleLen());
//                 memcpy(join_rec->data + left_->tupleLen(), rrec->data, right_->tupleLen());

//                 if (isconds(join_rec.get()))
//                 {
//                     // 条件满足，返回当前左表记录，且移动到下一左表记录
//                     left_->nextTuple();
//                     right_->beginTuple();
//                     return std::make_unique<RmRecord>(*lrec);
//                 }
//             }

//             // 如果右表无匹配，继续左表下一条记录（循环继续）
//             left_->nextTuple();
//             right_->beginTuple();
//         }
//         return nullptr;
//     }

//     // 使用预计算的列信息
//     bool iscond(const Condition &cond, const CondColInfo &col_info, const RmRecord *rec)
//     {
//         char *lhs = rec->data + col_info.lhs_col->offset;
//         char *rhs = nullptr;
//         ColType rhs_type;

//         if (cond.is_rhs_val)
//         {
//             throw SyntaxError("SemiJoin does not support right-hand side value comparison");
//         }
//         else
//         {
//             std::cout << "rhs_col: " << col_info.rhs_col->tab_name << "." << col_info.rhs_col->name << std::endl;
//             rhs_type = col_info.rhs_col->type;
//             rhs = rec->data + col_info.rhs_col->offset;
//         }

//         // 处理整数比较
//         if (col_info.lhs_col->type == TYPE_INT && rhs_type == TYPE_INT)
//         {
//             int lhs_val = *reinterpret_cast<int *>(lhs);
//             int rhs_val = *reinterpret_cast<int *>(rhs);

//             switch (cond.op)
//             {
//             case OP_EQ:
//                 return lhs_val == rhs_val;
//             case OP_NE:
//                 return lhs_val != rhs_val;
//             case OP_LT:
//                 return lhs_val < rhs_val;
//             case OP_GT:
//                 return lhs_val > rhs_val;
//             case OP_LE:
//                 return lhs_val <= rhs_val;
//             case OP_GE:
//                 return lhs_val >= rhs_val;
//             default:
//                 return false;
//             }
//         }
//         // 处理浮点数比较
//         else if (col_info.lhs_col->type == TYPE_FLOAT && rhs_type == TYPE_FLOAT)
//         {
//             float lhs_val = *reinterpret_cast<float *>(lhs);
//             float rhs_val = *reinterpret_cast<float *>(rhs);

//             switch (cond.op)
//             {
//             case OP_EQ:
//                 return lhs_val == rhs_val;
//             case OP_NE:
//                 return lhs_val != rhs_val;
//             case OP_LT:
//                 return lhs_val < rhs_val;
//             case OP_GT:
//                 return lhs_val > rhs_val;
//             case OP_LE:
//                 return lhs_val <= rhs_val;
//             case OP_GE:
//                 return lhs_val >= rhs_val;
//             default:
//                 return false;
//             }
//         }
//         // 处理混合类型比较
//         else if ((col_info.lhs_col->type == TYPE_INT && rhs_type == TYPE_FLOAT) ||
//                  (col_info.lhs_col->type == TYPE_FLOAT && rhs_type == TYPE_INT))
//         {
//             float lhs_val = (col_info.lhs_col->type == TYPE_INT) ? static_cast<float>(*reinterpret_cast<int *>(lhs)) : *reinterpret_cast<float *>(lhs);

//             float rhs_val = (rhs_type == TYPE_INT) ? static_cast<float>(*reinterpret_cast<int *>(rhs)) : *reinterpret_cast<float *>(rhs);

//             switch (cond.op)
//             {
//             case OP_EQ:
//                 return lhs_val == rhs_val;
//             case OP_NE:
//                 return lhs_val != rhs_val;
//             case OP_LT:
//                 return lhs_val < rhs_val;
//             case OP_GT:
//                 return lhs_val > rhs_val;
//             case OP_LE:
//                 return lhs_val <= rhs_val;
//             case OP_GE:
//                 return lhs_val >= rhs_val;
//             default:
//                 return false;
//             }
//         }
//         // 处理字符串比较
//         else if (col_info.lhs_col->type == TYPE_STRING || rhs_type == TYPE_STRING)
//         {
//             // 处理左侧字符串
//             std::string lhs_str(lhs, col_info.lhs_col->len);
//             // 移除尾部空格
//             lhs_str.erase(lhs_str.find_last_not_of(' ') + 1);

//             // 处理右侧值
//             std::string rhs_str;
//             if (cond.is_rhs_val)
//             {
//                 // 对于右侧值，使用原始长度
//                 rhs_str = std::string(rhs, cond.rhs_val.raw->size);
//             }
//             else
//             {
//                 rhs_str = std::string(rhs, col_info.rhs_col->len);
//             }
//             // 移除尾部空格
//             rhs_str.erase(rhs_str.find_last_not_of(' ') + 1);

//             int cmp = lhs_str.compare(rhs_str);

//             if (cond.op == OP_EQ)
//                 return cmp == 0;
//             if (cond.op == OP_NE)
//                 return cmp != 0;
//             if (cond.op == OP_LT)
//                 return cmp < 0;
//             if (cond.op == OP_GT)
//                 return cmp > 0;
//             if (cond.op == OP_LE)
//                 return cmp <= 0;
//             if (cond.op == OP_GE)
//                 return cmp >= 0;
//         }

//         throw IncompatibleTypeError(coltype2str(col_info.lhs_col->type), coltype2str(rhs_type));
//     }

//     bool isconds(const RmRecord *rec)
//     {
//         for (size_t i = 0; i < fed_conds_.size(); i++)
//         {
//             if (!iscond(fed_conds_[i], cond_cols_cache_[i], rec))
//             {
//                 return false;
//             }
//         }
//         return true;
//     }

//     // 列查找函数
//     const ColMeta *get_col(const std::vector<ColMeta> &rec_cols, const TabCol &target) const
//     {
//         for (const auto &col : rec_cols)
//         {
//             if (col.name == target.col_name && col.tab_name == target.tab_name)
//                 return &col;
//         }
//         return nullptr;
//     }

//     Rid &rid() override { return _abstract_rid; }

// private:
//     // 获取下一个有效记录
//     void fetchNextValidRecord()
//     {
//         // 在beginTuple中预取
//     }
// };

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
        : isend_(false)
    {
        // 左表在前，右表在后
        left_ = std::move(right);
        right_ = std::move(left);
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
        left_->beginTuple();
        isend_ = left_->is_end();
        if (isend_)
        {
            return;
        }

        right_->beginTuple();

        // 处理右表为空的情况
        if (right_->is_end())
        {
            nextTuple();
        }
        else
        {
            // 预取第一条记录
            fetchNextValidRecord();
        }
    }

    void nextTuple() override
    {
        if (isend_)
            return;

        while (true)
        {
            // 1. 处理当前左表对应的右表元组
            if (!right_->is_end())
            {
                right_->nextTuple();
                if (!right_->is_end())
                {
                    return; // 有效组合
                }
            }

            // 2. 移动到下一个左表元组
            left_->nextTuple();
            if (left_->is_end())
            {
                if (right_->is_end())
                {
                    // 如果右表也结束，设置结束标志
                    isend_ = true;
                }
                return;
            }

            // 3. 为新左表元组重置右表
            right_->beginTuple();

            // 4. 如果右表非空，立即返回第一个组合
            if (!right_->is_end())
            {
                return;
            }
            // 否则，右表为空，继续循环处理下一个左表元组
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        while (true)
        {
            if (isend_)
                return nullptr; // 遍历结束

            // 1. 获取当前左右记录
            auto lrec = left_->Next();
            auto rrec = right_->Next();
            if (!lrec || !rrec)
            {
                nextTuple(); // 推进游标
                continue;
            }

            // 2. 拼接记录并检查条件
            auto rec = std::make_unique<RmRecord>(len_);
            memcpy(rec->data, lrec->data, left_len_);
            memcpy(rec->data + left_len_, rrec->data, rrec->size);

            if (isconds(rec.get()))
            {
                return rec; // 找到满足条件的记录
            }

            nextTuple(); // 移动到下一个组合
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
            std::cout << "rhs_col: " << col_info.rhs_col->tab_name << "." << col_info.rhs_col->name << std::endl;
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