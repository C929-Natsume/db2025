/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "analyze.h"

/**
 * @description: 分析器，进行语义分析和查询重写，需要检查不符合语义规定的部分
 * @param {shared_ptr<ast::TreeNode>} parse parser生成的结果集
 * @return {shared_ptr<Query>} Query
 */
std::shared_ptr<Query> Analyze::do_analyze(std::shared_ptr<ast::TreeNode> parse)
{
    std::shared_ptr<Query> query = std::make_shared<Query>();
    if (auto x = std::dynamic_pointer_cast<ast::SelectStmt>(parse))
    {
        std::cout<<"begin to analyze parse"<<std::endl;
        // 处理表名
        query->tables = std::move(x->tabs);
        /** TODO: 检查表是否存在 */
        for (auto &tab_name : query->tables)
        {
            if (!sm_manager_->db_.is_table(tab_name))
            {
                throw TableNotFoundError(tab_name);
            }
        }
        std::vector<ColMeta> all_cols;
        //记录非聚集列
        std::vector<TabCol> non_aggr_cols;
        get_all_cols(query->tables, all_cols);
        // 处理target list，再target list中添加上表名，例如 a.id
        for (auto &sv_sel_col : x->agg_cols)
        {
            if(sv_sel_col->type == ast::ALL)
            {
                for (auto &col : all_cols)
                {
                    TabCol sel_col = {.tab_name = col.tab_name, .col_name = col.name};
                    query->cols.push_back(sel_col);
                    query->new_names.push_back({.has_name = false,.name = ""});
                    non_aggr_cols.push_back(sel_col);
                }
            }
            else if(sv_sel_col->type == ast::NONE)
            {
                TabCol sel_col = {.tab_name = sv_sel_col->col->tab_name, .col_name = sv_sel_col->col->col_name};
                sel_col = check_column(all_cols, sel_col);
                query->cols.push_back(sel_col);
                if(sv_sel_col->has_name)
                    query->new_names.push_back({.has_name = true,.name = sv_sel_col->name});
                else
                    query->new_names.push_back({.has_name = false,.name = ""});
                non_aggr_cols.push_back(sel_col);
            }
            else if(sv_sel_col->type == ast::COUNT_ALL)
            {
                Aggr aggr_col;
                aggr_col.name = sv_sel_col->name;
                aggr_col.type = convert_sv_type(sv_sel_col->type);
                query->cols.push_back({"", aggr_col.name});
                query->new_names.push_back({.has_name = false,.name = ""});
                query->aggrs.push_back(aggr_col);
            }
            else
            {
                Aggr aggr_col;
                aggr_col.name = sv_sel_col->name;
                std::printf("aggr_col name is %s\n",aggr_col.name);
                aggr_col.type = convert_sv_type(sv_sel_col->type);
                aggr_col.col = {.tab_name = sv_sel_col->col->tab_name, .col_name = sv_sel_col->col->col_name};
                std::printf("aggr_col.col name is %s\n",aggr_col.col.col_name);
                aggr_col.col = check_column(all_cols, aggr_col.col);
                query->cols.push_back({sv_sel_col->col->tab_name,aggr_col.name});
                query->new_names.push_back({.has_name = false,.name = ""});
                query->aggrs.push_back(aggr_col);
            }
        }

        // if (query->cols.empty())
        // {
        //     // select all columns
        //     for (auto &col : all_cols)
        //     {
        //         TabCol sel_col = {.tab_name = col.tab_name, .col_name = col.name};
        //         query->cols.push_back(sel_col);
        //     }
        // }
        // else
        // {
        //     // infer table name from column name
        //     for (auto &sel_col : query->cols)
        //     {
        //         sel_col = check_column(all_cols, sel_col); // 列元数据校验
        //     }
        // }

        for(auto &aggr_cond : x->aggr_conds)
        {
            if (aggr_cond->lhs->type != ast::NONE)
                throw InternalError("Aggregate function can't be used in WHERE clause");
        }
        // 处理where条件
        get_clause(x->conds, query->conds);
        check_clause(query->tables, query->conds);
        // 处理group by
        for(auto& col:x->group_bys_)
        {
            TabCol sel_col = {.tab_name = col->tab_name, .col_name = col->col_name};
            sel_col = check_column(all_cols, sel_col);
            query->group_by_.push_back(sel_col);
        }

        // 健壮性检查
        // 检查列表中是否有出现没有在 GROUP BY 子句中的非聚集列
        if (!x->group_bys_.empty()) 
        {
            for (auto& col: non_aggr_cols) {
                auto it = std::find(query->group_by_.begin(), query->group_by_.end(), col);
                if (it == query->group_by_.end()) 
                    throw Select_GroupByError();
            }
        }

        // 处理having_conds
        for(auto& cond:x->havings)
        {
            std::cout<<"begin to analyze having_conds"<<std::endl;
            auto lhs = cond->lhs_;
            if(lhs->type == ast::NONE)
            {
                TabCol sel_col = {.tab_name = lhs->col->tab_name, .col_name = lhs->col->col_name};
                Condition cond_;
                cond_.lhs_col = check_column(all_cols, sel_col);
                if (std::find(query->group_by_.begin(), query->group_by_.end(), cond_.lhs_col) == query->group_by_.end()) 
                   throw InternalError("NO_aggregate_column can't be used in HAVING clause");
                cond_.op = convert_sv_comp_op(cond->op);
                cond_.is_rhs_val = true;
                cond_.rhs_val = convert_sv_value(cond->rhs_);
                query->conds.push_back(cond_);
            }
            else if(lhs->type == ast::COUNT_ALL)
            {
                aggr_conds aggr_cond;
                Aggr aggr_col;
                aggr_col.type = convert_sv_type(lhs->type);
                aggr_cond.lhs= aggr_col;
                aggr_cond.op = convert_sv_comp_op(cond->op);
                aggr_cond.rhs = convert_sv_value(cond->rhs_);
                query->having_conds_.push_back(aggr_cond);
            }
            else
            {
                aggr_conds aggr_cond;
                Aggr aggr_col;
                aggr_col.col = {.tab_name = lhs->col->tab_name, .col_name = lhs->col->col_name};
                aggr_col.col = check_column(all_cols, aggr_col.col);
                aggr_col.type = convert_sv_type(lhs->type);
                aggr_cond.lhs = aggr_col;
                aggr_cond.op = convert_sv_comp_op(cond->op);
                aggr_cond.rhs = convert_sv_value(cond->rhs_);
                query->having_conds_.push_back(aggr_cond);
            }
        }
        // 处理limit
        query->limit = x->limit->val;
    }
    else if (auto x = std::dynamic_pointer_cast<ast::UpdateStmt>(parse))
    {
        /** TODO: */
        // 处理表名
        if (!sm_manager_->db_.is_table(x->tab_name))
        {
            throw TableNotFoundError(x->tab_name);
        }
        query->tables.push_back(x->tab_name);
        // 处理set子句
        SetClause set_clause;
        for (auto &sv_set_clause : x->set_clauses)
        {
            set_clause.lhs = {.tab_name = x->tab_name, .col_name = sv_set_clause->col_name};
            if (sv_set_clause->flag == true)
            {
                set_clause.rhs = {.tab_name = x->tab_name, .col_name = sv_set_clause->col_name};
                set_clause.op_ = convert_sv_op_(sv_set_clause->op_);
                set_clause.flag = true;
            }
            if (sv_set_clause->flag2 == true)
            {
                set_clause.rhs = {.tab_name = x->tab_name, .col_name = sv_set_clause->col_name};
                set_clause.flag2 = true;
            }
            set_clause.rhs_val = convert_sv_value(sv_set_clause->val);
            query->set_clauses.push_back(set_clause);
        }

        // 检查set子句中的列是否存在
        std::vector<ColMeta> all_cols;
        get_all_cols(query->tables, all_cols);
        for (auto &set_clause : query->set_clauses)
        {
            set_clause.lhs = check_column(all_cols, set_clause.lhs);
            if(set_clause.flag == true||set_clause.flag2 == true)
                set_clause.rhs = check_column(all_cols, set_clause.rhs);
        }

        // 处理where条件
        if (!x->conds.empty())
        {
            get_clause(x->conds, query->conds);
            check_clause({x->tab_name}, query->conds);
        }
    }
    else if (auto x = std::dynamic_pointer_cast<ast::DeleteStmt>(parse))
    {
        // 处理where条件
        get_clause(x->conds, query->conds);
        check_clause({x->tab_name}, query->conds);
    }
    else if (auto x = std::dynamic_pointer_cast<ast::InsertStmt>(parse))
    {
        // 处理insert 的values值
        for (auto &sv_val : x->vals)
        {
            query->values.push_back(convert_sv_value(sv_val));
        }
    }
    else
    {
        // do nothing
    }
    query->parse = std::move(parse);
    return query;
}

TabCol Analyze::check_column(const std::vector<ColMeta> &all_cols, TabCol target)
{
    std::cout<<"check_column"<<std::endl;
    if (target.tab_name.empty())
    {
        // Table name not specified, infer table name from column name
        std::string tab_name;
        for (auto &col : all_cols)
        {
            if (col.name == target.col_name)
            {
                if (!tab_name.empty())
                {
                    throw AmbiguousColumnError(target.col_name);
                }
                tab_name = col.tab_name;
            }
        }
        if (tab_name.empty())
        {
            throw ColumnNotFoundError(target.col_name);
        }
        target.tab_name = tab_name;
    }
    else
    {
        /** TODO: Make sure target column exists */
        for (auto &col : all_cols)
        {
            if (col.tab_name == target.tab_name && col.name == target.col_name)
            {
                return target;
            }
        }
        throw ColumnNotFoundError(target.tab_name + "." + target.col_name);
    }
    std::cout<<"check_column end"<<std::endl;
    return target;
}

void Analyze::get_all_cols(const std::vector<std::string> &tab_names, std::vector<ColMeta> &all_cols)
{
    for (auto &sel_tab_name : tab_names)
    {
        // 这里db_不能写成get_db(), 注意要传指针
        const auto &sel_tab_cols = sm_manager_->db_.get_table(sel_tab_name).cols;
        all_cols.insert(all_cols.end(), sel_tab_cols.begin(), sel_tab_cols.end());
    }
}

void Analyze::get_clause(const std::vector<std::shared_ptr<ast::BinaryExpr>> &sv_conds, std::vector<Condition> &conds)
{
    conds.clear();
    for (auto &expr : sv_conds)
    {
        if(expr->lhs->type != ast::NONE)
            throw InternalError("AGGR_type can't be used in WHERE clause");
        Condition cond;
        cond.lhs_col = {.tab_name = expr->lhs->col->tab_name, .col_name = expr->lhs->col->col_name};
        cond.op = convert_sv_comp_op(expr->op);
        if (auto rhs_val = std::dynamic_pointer_cast<ast::Value>(expr->rhs))
        {
            cond.is_rhs_val = true;
            cond.rhs_val = convert_sv_value(rhs_val);
        }
        else if (auto rhs_col = std::dynamic_pointer_cast<ast::Col>(expr->rhs))
        {
            cond.is_rhs_val = false;
            cond.rhs_col = {.tab_name = rhs_col->tab_name, .col_name = rhs_col->col_name};
        }
        conds.push_back(cond);
    }
}

void Analyze::check_clause(const std::vector<std::string> &tab_names, std::vector<Condition> &conds)
{
    // auto all_cols = get_all_cols(tab_names);
    std::vector<ColMeta> all_cols;
    get_all_cols(tab_names, all_cols);
    // Get raw values in where clause
    for (auto &cond : conds)
    {
        // Infer table name from column name
        cond.lhs_col = check_column(all_cols, cond.lhs_col);
        if (!cond.is_rhs_val)
        {
            cond.rhs_col = check_column(all_cols, cond.rhs_col);
        }
        TabMeta &lhs_tab = sm_manager_->db_.get_table(cond.lhs_col.tab_name);
        auto lhs_col = lhs_tab.get_col(cond.lhs_col.col_name);
        ColType lhs_type = lhs_col->type;
        ColType rhs_type;
        if (cond.is_rhs_val)
        {
            cond.rhs_val.init_raw(lhs_col->len);
            rhs_type = cond.rhs_val.type;
        }
        else
        {
            TabMeta &rhs_tab = sm_manager_->db_.get_table(cond.rhs_col.tab_name);
            auto rhs_col = rhs_tab.get_col(cond.rhs_col.col_name);
            rhs_type = rhs_col->type;
        }
        if (lhs_type != rhs_type)
        {
            if (lhs_type == TYPE_INT && rhs_type == TYPE_FLOAT)
            {
                // int can be converted to float
                continue;
            }
            else if (lhs_type == TYPE_FLOAT && rhs_type == TYPE_INT)
            {
                // float can be converted to int
                continue;
            }
            throw IncompatibleTypeError(coltype2str(lhs_type), coltype2str(rhs_type));
        }
    }
}

Value Analyze::convert_sv_value(const std::shared_ptr<ast::Value> &sv_val)
{
    Value val;
    if (auto int_lit = std::dynamic_pointer_cast<ast::IntLit>(sv_val))
    {
        val.set_int(int_lit->val);
    }
    else if (auto float_lit = std::dynamic_pointer_cast<ast::FloatLit>(sv_val))
    {
        val.set_float(float_lit->val);
    }
    else if (auto str_lit = std::dynamic_pointer_cast<ast::StringLit>(sv_val))
    {
        val.set_str(str_lit->val);
    }
    else
    {
        throw InternalError("Unexpected sv value type");
    }
    return val;
}

CompOp Analyze::convert_sv_comp_op(ast::SvCompOp op)
{
    std::map<ast::SvCompOp, CompOp> m = {
        {ast::SV_OP_EQ, OP_EQ},
        {ast::SV_OP_NE, OP_NE},
        {ast::SV_OP_LT, OP_LT},
        {ast::SV_OP_GT, OP_GT},
        {ast::SV_OP_LE, OP_LE},
        {ast::SV_OP_GE, OP_GE},
    };
    return m.at(op);
}


AggrType Analyze::convert_sv_type(ast::AggrType aggr_type) {
    switch (aggr_type) {
        case ast::COUNT_col:
            return AGGR_COUNT_col;
        case ast::MAX_:
            return AGGR_MAX;
        case ast::MIN_:
            return AGGR_MIN;
        case ast::SUM_:
            return AGGR_SUM;
        case ast::AVG_:
            return AGGR_AVG;
        case ast::COUNT_ALL:
            return AGGR_COUNT_ALL;
        case ast::NONE:
            return AGGR_NONE;
        case ast::ALL:
            return AGGR_ALL;
        default:
            break;
    }
}

Arithop Analyze::convert_sv_op_(ast::SvArithOp op) {
    switch (op) {
        case ast::SV_OP_ADD:
            return OP_ADD;
        case ast::SV_OP_DIV:
            return OP_DIV;
        case ast::SV_OP_MUL:
            return OP_MUL;
        case ast::SV_OP_SUB:
            return OP_SUB;
        case ast::R_SV_OP_DIV:
            return R_OP_DIV;
        case ast::R_SV_OP_SUB:
            return R_OP_SUB;
        default:
            break;
    }
}