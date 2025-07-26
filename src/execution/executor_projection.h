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
#include <cassert>
#include <iostream>

class ProjectionExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> prev_; // 子执行器
    std::vector<ColMeta> cols_;              // 投影后的列元数据
    size_t len_;                             // 投影后记录的长度
    std::vector<size_t> sel_idxs_;           // 选择的列索引

    // 当前状态
    std::unique_ptr<RmRecord> current_record_ = nullptr;
    bool is_end_ = true;

public:
    ProjectionExecutor(std::unique_ptr<AbstractExecutor> prev, const std::vector<TabCol> &sel_cols, std::vector<new_name> new_names)
        : prev_(std::move(prev))
    {
        std::cout << "new_names size: " << new_names.size() << std::endl;
        // 验证输入
        if (!prev_)
        {
            throw std::invalid_argument("Previous executor is null");
        }

        auto &prev_cols = prev_->cols();
        if (prev_cols.empty())
        {
            throw InternalError("Previous executor has no columns");
        }

        // 计算投影后的列和长度
        size_t curr_offset = 0;
        for (auto &sel_col : sel_cols)
        {
            // 查找列
            auto it = std::find_if(prev_cols.begin(), prev_cols.end(),
                                   [&](const ColMeta &col)
                                   {
                                       return col.tab_name == sel_col.tab_name &&
                                              col.name == sel_col.col_name;
                                   });

            if (it == prev_cols.end())
            {
                throw ColumnNotFoundError(sel_col.tab_name + "." + sel_col.col_name);
            }

            int distance = std::distance(prev_cols.begin(), it);
            std::cout << "distance: " << distance << std::endl;
            sel_idxs_.push_back(std::distance(prev_cols.begin(), it));

            // 创建新的列元数据
            ColMeta new_col = *it;
            new_col.offset = curr_offset;
            curr_offset += new_col.len;
            if (new_names[distance].has_name)
            {
                std::cout << "第" << distance << "列有别名" << std::endl;
                new_col.name = new_names[distance].name;
            }

            cols_.push_back(new_col);
        }
        len_ = curr_offset;
    }

    std::string getType() override { return "ProjectionExecutor"; }

    size_t tupleLen() const override { return len_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    bool is_end() const override
    {
        return is_end_;
    }

    void beginTuple() override
    {
        prev_->beginTuple();
        is_end_ = prev_->is_end();
        fetchNextValidRecord();
    }

    void nextTuple() override
    {
        if (is_end_)
            return;

        prev_->nextTuple();
        fetchNextValidRecord();
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (is_end_)
        {
            return nullptr;
        }

        // 返回当前记录的投影
        auto pro_rec = std::make_unique<RmRecord>(len_);
        if (!pro_rec || pro_rec->size < len_)
        {
            throw InternalError("Failed to allocate projection record");
        }

        // 执行投影
        for (size_t i = 0; i < cols_.size(); i++)
        {
            size_t idx = sel_idxs_[i];
            auto &col = cols_[i];
            auto &prev_col = prev_->cols()[idx];

            memcpy(pro_rec->data + col.offset,
                   current_record_->data + prev_col.offset,
                   col.len);
        }

        return pro_rec;
    }

    Rid &rid() override
    {
        return prev_->rid();
    }

private:
    // 获取下一个有效记录
    void fetchNextValidRecord()
    {
        is_end_ = prev_->is_end();
        if (is_end_)
        {
            current_record_ = nullptr;
            return;
        }

        // 获取当前记录
        current_record_ = prev_->Next();
        if (!current_record_)
        {
            is_end_ = true;
        }
    }
};