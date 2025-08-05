/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction/watermark.h"


auto Watermark::AddTxn(timestamp_t read_ts) -> void 
{
    // 增加指定读时间戳的事务计数
    if (current_reads_.find(read_ts) != current_reads_.end())
        current_reads_[read_ts]++;
    else 
    {
        current_reads_[read_ts] = 1;
        // 更新水印，确保它不高于最低的读时间戳
        if (read_ts < watermark_)
            watermark_ = read_ts;
    }
}

auto Watermark::RemoveTxn(timestamp_t read_ts) -> void 
{
    // 减少指定读时间戳的事务计数
    if (current_reads_.find(read_ts) != current_reads_.end()) 
    {
        current_reads_[read_ts]--;
        if (current_reads_[read_ts] == 0) 
        {
            current_reads_.erase(read_ts);
            
            // 只有当删除整个时间戳条目时才需要重新计算水印
            if (!current_reads_.empty())
                watermark_ = current_reads_.begin()->first;
            else 
                // 如果没有活跃的读事务，则水印为当前提交时间戳
                watermark_ = commit_ts_;
        }
    }
}


void Watermark::UpdateCommitTs(timestamp_t commit_ts) 
{
    commit_ts_ = commit_ts;
    // 如果没有活跃的读事务，则更新水印为最新的提交时间戳
    if (current_reads_.empty())
        watermark_ = commit_ts_;
}

timestamp_t Watermark::GetWatermark() 
{
    return watermark_;
}

bool Watermark::is_Read_empty() const 
{
    return current_reads_.empty();
}
