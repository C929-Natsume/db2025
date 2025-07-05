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

// class ProjectionExecutor : public AbstractExecutor
// {
// private:
//     std::unique_ptr<AbstractExecutor> prev_; // 投影节点的儿子节点
//     std::vector<ColMeta> cols_;              // 需要投影的字段
//     size_t len_;                             // 字段总长度
//     std::vector<size_t> sel_idxs_;           // 索引在prev_的cols中的位置

// public:
//     ProjectionExecutor(std::unique_ptr<AbstractExecutor> prev, const std::vector<TabCol> &sel_cols)
//     {
//         prev_ = std::move(prev);

//         size_t curr_offset = 0;
//         auto &prev_cols = prev_->cols();
//         for (auto &sel_col : sel_cols)
//         {
//             auto pos = get_col(prev_cols, sel_col);
//             sel_idxs_.push_back(pos - prev_cols.begin());
//             auto col = *pos;
//             col.offset = curr_offset;
//             curr_offset += col.len;
//             cols_.push_back(col);
//         }
//         len_ = curr_offset;
//     }

//     size_t tupleLen() const override { return len_; };

//     const std::vector<ColMeta> &cols() const override { return cols_; };

//     bool is_end() const override
//     {
//         if (_abstract_rid.page_no != -1)
//         {
//             return false;
//         }
//         else
//         {
//             return true;
//         }
//     };

//     void beginTuple() override
//     {
//         prev_->beginTuple();
//     }

//     void nextTuple() override
//     {
//         prev_->nextTuple();
//     }

//     std::unique_ptr<RmRecord> Next() override
//     {
//         auto prev_cols = prev_->cols();
//         auto rec = prev_->Next();
//         if (!rec)
//         {
//             std::cout << "ProjectionExecutor: No more records in previous executor." << std::endl;
//             return nullptr; // 没有更多记录
//         }

//         auto pro_cols = cols_;
//         auto pro_rec = std::make_unique<RmRecord>(len_);
//         for (size_t i = 0; i < pro_cols.size(); i++)
//         {
//             auto &col = pro_cols[i];
//             auto &prev_col = prev_cols[sel_idxs_[i]];
//             if (col.type != prev_col.type)
//             {
//                 throw IncompatibleTypeError(coltype2str(col.type), coltype2str(prev_col.type));
//             }
//             memcpy(pro_rec->data + col.offset, rec->data + prev_col.offset, col.len);
//         }
//         return pro_rec; // 返回投影后的记录
//     }

//     Rid &rid() override { return _abstract_rid; }
// };

#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <cassert>

class ProjectionExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> prev_; // 投影节点的儿子节点
    std::vector<ColMeta> cols_;              // 需要投影的字段
    size_t len_;                             // 字段总长度
    std::vector<size_t> sel_idxs_;           // 索引在prev_的cols中的位置
    bool is_end_ = false;                    // 明确跟踪结束状态

public:
    ProjectionExecutor(std::unique_ptr<AbstractExecutor> prev, const std::vector<TabCol> &sel_cols)
        : prev_(std::move(prev))
    {

        size_t curr_offset = 0;
        auto &prev_cols = prev_->cols();

        // 确保源执行器有列定义
        if (prev_cols.empty())
        {
            throw InternalError("Previous executor has no columns");
        }

        for (auto &sel_col : sel_cols)
        {
            auto pos = get_col(prev_cols, sel_col);
            if (pos == prev_cols.end())
            {
                throw ColumnNotFoundError(sel_col.col_name);
            }

            sel_idxs_.push_back(std::distance(prev_cols.begin(), pos));
            auto col = *pos;
            col.offset = curr_offset;
            curr_offset += col.len;
            cols_.push_back(col);
        }
        len_ = curr_offset;
    }

    size_t tupleLen() const override { return len_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    bool is_end() const override
    {
        return is_end_ || prev_->is_end();
    }

    void beginTuple() override
    {
        prev_->beginTuple();
        is_end_ = false;
    }

    void nextTuple() override
    {
        prev_->nextTuple();
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (is_end_)
        {
            return nullptr;
        }

        // 从子执行器获取记录
        auto rec = prev_->Next();
        if (!rec)
        {
            is_end_ = true;
            return nullptr;
        }

        auto prev_cols = prev_->cols();
        auto pro_rec = std::make_unique<RmRecord>(len_);

        // 确保缓冲区初始化
        if (pro_rec->size != len_)
        {
            return nullptr;
        }

        // 计算源记录的总长度
        size_t prev_len = 0;
        if (!prev_cols.empty())
        {
            prev_len = prev_cols.back().offset + prev_cols.back().len;
        }

        for (size_t i = 0; i < cols_.size(); i++)
        {
            auto &col = cols_[i];
            size_t idx = sel_idxs_[i];

            if (idx >= prev_cols.size())
            {
                continue;
            }

            auto &prev_col = prev_cols[idx];

            // 验证类型兼容性
            // if (col.type != prev_col.type)
            // {
            //     throw IncompatibleTypeError(coltype2str(col.type), coltype2str(prev_col.type));
            // }

            // 安全拷贝数据
            memcpy(pro_rec->data + col.offset, rec->data + prev_col.offset, col.len);
        }

        return pro_rec;
    }

    Rid &rid() override
    {
        return prev_->rid();
    }
};