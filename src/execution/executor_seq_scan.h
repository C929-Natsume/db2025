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

class SeqScanExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表的名称
    std::vector<Condition> conds_;     // scan的条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // scan后生成的记录的字段
    size_t len_;                       // scan后生成的每条记录的长度
    std::vector<Condition> fed_conds_; // 同conds_，两个字段相同

    Rid rid_;
    std::unique_ptr<RecScan> scan_; // table_iterator

    SmManager *sm_manager_;

public:
    SeqScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = std::move(tab_name);
        conds_ = std::move(conds);
        TabMeta &tab = sm_manager_->db_.get_table(tab_name_);
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab.cols;
        len_ = cols_.back().offset + cols_.back().len;

        context_ = context;

        fed_conds_ = conds_;

        scan_ = std::make_unique<RmScan>(fh_); // 初始化扫描器
    }

    size_t tupleLen() const override { return len_; };

    bool is_end() const override
    {
        if (_abstract_rid.page_no != -1)
        {
            return false;
        }
        else
        {
            return true;
        }
    };

    const std::vector<ColMeta> &cols() const
    {
        return this->cols_;
    };

    void beginTuple() override
    {
        nextTuple();
    }

    void nextTuple() override
    {
        bool next = true, find = false;
        while (!scan_->is_end())
        { // 寻找满足条件的下一条记录
            std::unique_ptr<RmRecord> rec = fh_->get_record(scan_->rid(), context_);
            next = true; // 重置next为true

            for (auto cond : conds_) // 遍历所有条件
            {
                if (cond.lhs_col.tab_name != tab_name_)
                {
                    continue;
                } // 不在当前表

                // 获取条件信息
                auto col = get_col(cols_, cond.lhs_col);
                auto val = cond.rhs_val;
                auto op = cond.op;

                // 值转字符串
                if (val.type != TYPE_STRING)
                {
                    if (val.type == TYPE_INT)
                    {
                        val.str_val = std::to_string(val.int_val);
                    }
                    else
                    {
                        val.str_val = std::to_string(val.float_val);
                    }
                }

                // 列值转字符串
                std::string col_str;
                char *col_ptr = rec->data + col->offset;
                switch (col->type)
                {
                case TYPE_INT:
                    col_str = std::to_string(*(int *)col_ptr);
                    break;
                case TYPE_FLOAT:
                    col_str = std::to_string(*(float *)col_ptr);
                    break;
                case TYPE_STRING:
                    col_str = std::string((char *)col_ptr, col->len);
                    col_str.resize(strlen(col_str.c_str()));
                    break;
                default:
                    break;
                }

                // 比较操作
                // if (col->type != val.type)
                // {
                //     throw IncompatibleTypeError(coltype2str(col->type), coltype2str(val.type));
                // }
                switch (op)
                {
                case OP_EQ:
                    if (strncmp(col_str.c_str(), val.str_val.c_str(), col->len))
                    {
                        std::cout << "SeqScanExecutor: OP_EQ failed for " << col_str << " and " << val.str_val << std::endl;
                        next = false;
                    }
                    break;

                case OP_NE:
                    if (!strncmp(col_str.c_str(), val.str_val.c_str(), col->len))
                    {
                        next = false;
                    }
                    break;

                case OP_LT:
                    if (strncmp(col_str.c_str(), val.str_val.c_str(), col->len) >= 0)
                    {
                        next = false;
                    }
                    break;

                case OP_GT:
                    if (strncmp(col_str.c_str(), val.str_val.c_str(), col->len) <= 0)
                    {
                        next = false;
                    }
                    break;

                case OP_LE:
                    if (strncmp(col_str.c_str(), val.str_val.c_str(), col->len) > 0)
                    {
                        next = false;
                    }
                    break;

                case OP_GE:
                    if (strncmp(col_str.c_str(), val.str_val.c_str(), col->len) < 0)
                    {
                        next = false;
                    }
                    break;

                default:
                    throw RMDBError("Unsupported comparison operator in SeqScanExecutor");
                    break;
                }

                if (!next)
                {
                    break;
                }
            }

            if (next) // 找到满足条件的记录
            {
                _abstract_rid = scan_->rid();
                scan_->next();
                find = true;
                break;
            }
            scan_->next(); // 未找到继续扫描下一条记录
        }

        if (!find) // 无符合条件记录
        {
            _abstract_rid.page_no = -1;
            scan_ = std::make_unique<RmScan>(fh_);
        }
    }

    std::unique_ptr<RmRecord> Next() override
    {
        if (_abstract_rid.page_no != -1)
        {
            std::unique_ptr<RmRecord> rec = fh_->get_record(_abstract_rid, context_);
            return rec;
        }

        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};