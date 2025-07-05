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

class UpdateExecutor : public AbstractExecutor
{
private:
    TabMeta tab_;                        // 表元数据 (更新对象)
    std::vector<Condition> conds_;       // where条件
    RmFileHandle *fh_;                   // 表记录文件处理
    std::vector<Rid> rids_;              // 表记录 (更新对象的rid)
    std::string tab_name_;               // 表名（更新对象）
    std::vector<SetClause> set_clauses_; // set子句
    SmManager *sm_manager_;              // 系统管理器

public:
    UpdateExecutor(SmManager *sm_manager, const std::string &tab_name, std::vector<SetClause> set_clauses,
                   std::vector<Condition> conds, std::vector<Rid> rids, Context *context)
    {
        sm_manager_ = sm_manager;
        tab_name_ = tab_name;
        set_clauses_ = set_clauses;
        tab_ = sm_manager_->db_.get_table(tab_name);
        fh_ = sm_manager_->fhs_.at(tab_name).get();
        conds_ = conds;
        rids_ = rids;
        context_ = context;
    }
    std::unique_ptr<RmRecord> Next() override
    {
        if (rids_.empty())
        {
            return nullptr; // 没有更多记录
        }

        for (auto &rid : rids_)
        {
            std::unique_ptr<RmRecord> rec = fh_->get_record(rid, context_);
            if (!rec)
            {
                continue; // 如果记录不存在，跳过
            }

            // 处理clause
            for (const auto &clause : set_clauses_)
            {
                auto col = tab_.get_col(clause.lhs.col_name);
                auto val = clause.rhs;

                if (col->type != val.type)
                {
                    if (col->type == TYPE_INT && val.type == TYPE_FLOAT)
                    {
                        val.int_val = static_cast<int>(val.float_val);
                        if (val.float_val != val.int_val) // 检查是否有精度损失
                        {
                            throw IncompatibleTypeError(coltype2str(col->type), coltype2str(val.type));
                        }
                    }
                    else if (col->type == TYPE_FLOAT && val.type == TYPE_INT)
                    {
                        val.float_val = static_cast<float>(val.int_val);
                    }
                    else
                    {
                        throw IncompatibleTypeError(coltype2str(col->type), coltype2str(val.type));
                    }
                }

                // 更新记录
                if (col->type == TYPE_INT)
                {
                    *(int *)(rec->data + col->offset) = val.int_val;
                }
                else if (col->type == TYPE_FLOAT)
                {
                    *(float *)(rec->data + col->offset) = val.float_val;
                }
                else if (col->type == TYPE_STRING)
                {
                    memcpy(rec->data + col->offset, val.str_val.c_str(), col->len);
                }
                else
                {
                    throw IncompatibleTypeError(coltype2str(col->type), coltype2str(val.type));
                }
            }
            // 更新记录文件
            fh_->update_record(rid, rec->data, context_);
        }
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};