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

    Rid rid_;
    std::unique_ptr<RmScan> scan_; // table_iterator

    SmManager *sm_manager_;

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
    SeqScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, Context *context)
        : isend_(false)
    {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = cols_.back().offset + cols_.back().len;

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
            std::unique_ptr<RmRecord> rec = fh_->get_record(current_rid, context_);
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
        // std::cout<<"end seq_scan nexttuple"<<std::endl;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        // std::cout<<"start seq_scan next"<<std::endl;
        if (isend_)
        {
            return nullptr;
        }
        auto rec = fh_->get_record(_abstract_rid, context_);
        if (!rec)
        {
            return nullptr; // 如果记录不存在，返回空指针
        }
        // 返回当前记录的投影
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