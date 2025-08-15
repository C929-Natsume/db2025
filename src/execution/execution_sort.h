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

class SortExecutor : public AbstractExecutor
{
private:
    std::unique_ptr<AbstractExecutor> prev_;
    std::vector<ColMeta> cols_;    // 表中所含字段
    std::vector<ColMeta> orderby_; // 排序字段
    std::vector<bool> is_desc_;    // 排序字段是否降序
    int limit_num;                 // 排序结果限制数量
    std::vector<page_id_t> pages_arr;
    size_t tuple_num;
    int tuple_len_;
    std::string temp_file_name_;
    int temp_fd_;
    RmManager *rm_manager_;
    BufferPoolManager *bpm_;
    int page_num_per_block_;
    int tuple_per_page_;
    int tuple_num_;
    int page_num_;
    int read_;
    int write_;
    int offset_;

    struct Record_cols_on_sort
    {
        std::vector<Value> order_cols_vals_;
        RmRecord record_;
        std::vector<bool> is_desc_rec;

        friend bool operator<(const Record_cols_on_sort &r1, const Record_cols_on_sort &r2)
        {
            // std::cout<<"enter operator <"<<std::endl;
            for (size_t i = 0; i < r1.order_cols_vals_.size(); i++)
            {
                if (Value::Cmp(r1.order_cols_vals_.at(i), r2.order_cols_vals_.at(i), OP_EQ))
                    continue;
                if (r1.is_desc_rec.at(i))
                    return Value::Cmp(r1.order_cols_vals_.at(i), r2.order_cols_vals_.at(i), OP_GT);
                return Value::Cmp(r1.order_cols_vals_.at(i), r2.order_cols_vals_.at(i), OP_LT);
            }
            return false;
        }
    };

public:
    SortExecutor(std::unique_ptr<AbstractExecutor> prev, std::vector<TabCol> order_cols_arr, std::vector<bool> is_desc_arr, SmManager *sm_manager, int limit)
    {
        prev_ = std::move(prev);
        cols_ = prev_->cols();
        for (auto &order_col : order_cols_arr)
        {
            for (auto &col : cols_)
            {
                if (order_col.col_name == col.name && order_col.tab_name == col.tab_name)
                {
                    ColMeta c =
                        {
                            .tab_name = col.tab_name,
                            .name = col.name,
                            .type = col.type,
                            .len = col.len,
                            .offset = col.offset,
                        };
                    orderby_.push_back(c);
                    break;
                }
            }
        }
        is_desc_ = std::move(is_desc_arr);
        tuple_len_ = static_cast<int>(prev_->tupleLen());
        rm_manager_ = sm_manager->get_rm_manager();
        bpm_ = sm_manager->get_bpm();
        page_num_per_block_ = 50;
        tuple_per_page_ = PAGE_SIZE / tuple_len_;
        offset_ = 0;
        limit_num = limit;
    }

    void beginTuple() override
    {
        // std::cout<<"begin to sort Tuple"<<std::endl;
        // std::cout<<"is_desc_ size: "<<is_desc_.size()<<std::endl;
        offset_ = 0;
        tuple_num_ = 0;
        tuple_per_page_ = PAGE_SIZE / tuple_len_;
        int tuple_per_block = page_num_per_block_ * tuple_per_page_;
        std::vector<Record_cols_on_sort> records;
        temp_file_name_ = get_temp_file_name(orderby_);
        temp_file_name_ = rm_manager_->create_temp_file(temp_file_name_);
        temp_fd_ = rm_manager_->open_temp_file(temp_file_name_);
        // std::cout << "temp_file_name_: " << temp_file_name_ << std::endl;
        // std::cout << "temp_fd_: " << temp_fd_ << std::endl;
        // std::cout << "tuple_per_block: " << tuple_per_block << std::endl;
        // std::cout<<"tuple_per_page_: "<<tuple_per_page_<<std::endl;
        // 分块读取数据并排序后写入临时文件
        for (prev_->beginTuple(); !prev_->is_end();)
        {
            records.clear();

            while (records.size() < tuple_per_block && !prev_->is_end())
            {
                auto tuple = prev_->Next();

                Record_cols_on_sort sub_record =
                    {
                        .order_cols_vals_ = get_order_val(tuple->data),
                        .record_ = *(tuple),
                        .is_desc_rec = is_desc_};

                records.push_back(sub_record);

                prev_->nextTuple();
            }
            // std::cout<<"Sorting..."<<std::endl;
            // std::cout<<"records size: "<<records.size()<<std::endl;
            // std::cout<<"order_cols_vals_ size: "<<records[0].order_cols_vals_.size()<<std::endl;
            // std::cout<<"is_desc_rec size: "<<records[0].is_desc_rec.size()<<std::endl;
            std::sort(records.begin(), records.end());
            // std::cout<<"Sorting done..."<<std::endl;
            for (const auto &rec : records)
                insert_tuple(tuple_num_++, rec.record_.data, 0);
        }

        // std::cout<<"已经对临时文件按块排序完成"<<std::endl;
        if (tuple_num_ % tuple_per_page_ == 0)
            page_num_ = tuple_num_ / tuple_per_page_;
        else
            page_num_ = (tuple_num_ / tuple_per_page_) + 1;
        if (page_num_ == 1)
        {
            write_ = 0;
            return;
        }
        // 初始化写区
        char *buf = new char[tuple_len_];
        memset(buf, 0, tuple_len_);
        for (int i = 0; i < tuple_num_; ++i)
            insert_tuple(i, buf, 1);

        read_ = 0;
        write_ = 1;

        // 多轮归并排序
        int block_size = page_num_per_block_;
        while (block_size < page_num_)
        {
            processMerge(block_size, tuple_per_block);
            std::swap(read_, write_);
            block_size *= 2;
            tuple_per_block *= 2;
        }

        std::swap(read_, write_);
        delete[] buf;
    }

    void nextTuple() override
    {
        offset_++;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        char *data = read_tuple(offset_, write_);
        return std::make_unique<RmRecord>(tuple_len_, data);
    }

    bool is_end() const override
    {
        // std::cout<<"limit_num"<<limit_num<<std::endl;
        // std::cout<<"tuple_num_: "<<tuple_num_<<std::endl;
        if (limit_num)
        {
            if (tuple_num_ >= limit_num)
                return offset_ >= limit_num;
        }
        return offset_ == tuple_num_;
    }

    Rid &rid() override { return _abstract_rid; }

    const std::vector<ColMeta> &cols() const override
    {
        return cols_;
    }

    size_t tupleLen() const override
    {
        return static_cast<size_t>(tuple_len_);
    }

    inline std::string get_temp_file_name(std::vector<ColMeta> orderby_)
    {
        std::string temp_file_name;
        for (auto &order_by : orderby_)
        {
            temp_file_name += (order_by.tab_name + "_" + order_by.name);
        }
        return temp_file_name;
    }

    void processMerge(int block_size, int tuple_per_block)
    {
        int block_num;
        if (tuple_num_ % block_size == 0)
            block_num = tuple_num_ / block_size;
        else
            block_num = tuple_num_ / block_size + 1;
        for (int i = 0; i < block_num; i += 2)
        {
            int left_end = std::min(tuple_num_, (i + 1) * tuple_per_block);
            int right_end = std::min(tuple_num_, (i + 2) * tuple_per_block);

            if (left_end == right_end)
            {
                handleSingleBlock(left_end, read_, write_);
                break;
            }

            mergeTwoSegments(i, block_size, tuple_per_block, read_, write_);
        }
    }

    void handleSingleBlock(int end, int src_, int dst_)
    {
        int offset = 0;
        while (offset < end)
        {
            char *data = read_tuple(offset, src_);
            write_tuple(offset++, data, dst_);
        }
    }

    void mergeTwoSegments(int i, int block_size, int tuple_per_block, int src_, int dst_)
    {
        int left_offset = i * tuple_per_block;
        int right_offset = (i + 1) * tuple_per_block;
        int left_end = std::min(tuple_num_, (i + 1) * tuple_per_block);
        int right_end = std::min(tuple_num_, (i + 2) * tuple_per_block);
        int offset = 0;

        while (left_offset < left_end || right_offset < right_end)
        {
            char *left_data = nullptr;
            char *right_data = nullptr;

            if (left_offset >= left_end)
            {
                right_data = read_tuple(right_offset, src_);
                write_tuple(offset++, right_data, dst_);
                right_offset++;
                continue;
            }

            if (right_offset >= right_end)
            {
                left_data = read_tuple(left_offset, src_);
                write_tuple(offset++, left_data, dst_);
                left_offset++;
                continue;
            }

            left_data = read_tuple(left_offset, src_);
            right_data = read_tuple(right_offset, src_);

            auto order = order_cmp(left_data, right_data);
            if (order == OP_LT)
            {
                write_tuple(offset++, left_data, dst_);
                left_offset++;
            }
            else if (order == OP_GT)
            {
                write_tuple(offset++, right_data, dst_);
                right_offset++;
            }
            else
            {
                write_tuple(offset, left_data, dst_);
                write_tuple(offset, right_data, dst_);
                left_offset++;
                right_offset++;
                offset++;
            }
        }
    }

    inline CompOp order_cmp(char *left_tuple, char *right_tuple)
    {
        auto left_order = get_order_val(left_tuple);
        auto right_order = get_order_val(right_tuple);
        for (int i = 0; i < left_order.size(); i++)
        {
            if (Value::Cmp(left_order.at(i), right_order.at(i), OP_GT) && is_desc_.at(i))
            {
                return OP_LT;
            }
            if (Value::Cmp(left_order.at(i), right_order.at(i), OP_GT) && !is_desc_.at(i))
            {
                return OP_GT;
            }
            if (Value::Cmp(left_order.at(i), right_order.at(i), OP_LT) && is_desc_.at(i))
            {
                return OP_GT;
            }
            if (Value::Cmp(left_order.at(i), right_order.at(i), OP_LT) && !is_desc_.at(i))
            {
                return OP_LT;
            }
        }
        return OP_EQ;
    }
    std::vector<Value> get_order_val(char *data)
    {
        std::vector<Value> vals;

        for (auto &col_meta : orderby_)
        {
            Value val;
            val.type = col_meta.type;

            char *col = new char[col_meta.len];
            memset(col, 0, col_meta.len);
            memcpy(col, data + col_meta.offset, col_meta.len);

            if (col_meta.type == TYPE_INT)
            {
                auto int_val = *(int *)(col);
                val.int_val = int_val;
            }
            else if (col_meta.type == TYPE_FLOAT)
            {
                auto float_val = *(float *)(col);
                val.float_val = float_val;
            }
            else if (col_meta.type == TYPE_STRING)
            {
                auto str_val = std::string(col, col_meta.len);
                str_val.resize(strlen(str_val.c_str()));
                val.str_val = str_val;
            }
            vals.push_back(val);
        }
        return vals;
    }

    inline char *read_tuple(int offset, int flag)
    {
        page_id_t page_idx = (offset + flag * tuple_num_) / tuple_per_page_;
        int page_offset = (offset + flag * tuple_num_) % tuple_per_page_;
        PageId page_id{
            .fd = temp_fd_,
            .page_no = pages_arr[page_idx]};
        return bpm_->fetch_page(page_id)->get_data() + page_offset * tuple_len_;
    }

    inline void write_tuple(int offset, char *data, int flag)
    {
        int page_offset = (offset + flag * tuple_num_) % tuple_per_page_;
        page_id_t page_idx = (offset + flag * tuple_num_) / tuple_per_page_;
        PageId page_id{
            .fd = temp_fd_,
            .page_no = pages_arr[page_idx]};
        Page *page = bpm_->fetch_page(page_id);
        memcpy(page->get_data() + page_offset * tuple_len_, data, tuple_len_);
        bpm_->unpin_page(page_id, true);
    }

    inline void insert_tuple(int offset, char *data, int flag)
    {
        int page_offset = (offset + flag * tuple_num_) % tuple_per_page_;
        PageId page_id{.fd = temp_fd_, .page_no = 0};
        if (page_offset == 0)
        {
            bpm_->new_page(&page_id);
            pages_arr.push_back(page_id.page_no);
        }
        else
        {
            page_id_t page_idx = (offset + flag * tuple_num_) / tuple_per_page_;
            page_id.page_no = pages_arr[page_idx];
        }
        Page *page = bpm_->fetch_page(page_id);
        memcpy(page->get_data() + page_offset * tuple_len_, data, tuple_len_);
        bpm_->unpin_page(page_id, true);
    }
};