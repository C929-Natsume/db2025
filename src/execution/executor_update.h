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
        for (const auto &rid : rids_)
        {
            // 更新记录
            RmRecord rec(fh_->get_file_hdr().record_size);
            fh_->get_record(rid, context_);
            for (auto &set_clause : set_clauses_)
            {
                // 查找set子句中的列
                auto &col = tab_.cols[0];
                bool found = false;
                for (size_t i = 0; i < tab_.cols.size(); ++i)
                {
                    if (tab_.cols[i].name == set_clause.lhs.col_name && tab_.cols[i].tab_name == set_clause.lhs.tab_name)
                    {
                        col = tab_.cols[i];
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    throw ColumnNotFoundError(set_clause.lhs.col_name);
                }
                // 检查类型兼容性并更新记录
                auto &val = set_clause.rhs;
                if (col.type != val.type)
                {
                    if (col.type == TYPE_FLOAT && val.type == TYPE_INT)
                    {
                        // float can be converted to int
                        val.float_val = val.int_val;
                    }
                    else
                        throw IncompatibleTypeError(coltype2str(col.type), coltype2str(val.type));
                }
                val.init_raw(col.len);
                memcpy(rec.data + col.offset, val.raw->data, col.len);
            }
            fh_->update_record(rid, rec.data, context_);
        }
        rids_.clear(); // 清空已更新的记录
        return nullptr;
    }

    Rid &rid() override { return _abstract_rid; }
};