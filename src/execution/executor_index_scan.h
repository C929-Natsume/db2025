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
#include "limits.h"
#include "float.h"

class IndexScanExecutor : public AbstractExecutor
{
private:
    std::string tab_name_;             // 表名称
    TabMeta tab_;                      // 表的元数据
    std::vector<Condition> conds_;     // 扫描条件
    RmFileHandle *fh_;                 // 表的数据文件句柄
    std::vector<ColMeta> cols_;        // 需要读取的字段
    size_t len_;                       // 选取出来的一条记录的长度
    std::vector<Condition> fed_conds_; // 扫描条件，和conds_字段相同

    std::vector<std::string> index_col_names_; // index scan涉及到的索引包含的字段
    IndexMeta index_meta_;                     // index scan涉及到的索引元数据
    std::string index_name_;                   // index scan所使用的索引名

    Rid rid_;
    std::unique_ptr<RecScan> scan_;

    SmManager *sm_manager_;

public:
    IndexScanExecutor(SmManager *sm_manager, std::string tab_name, std::vector<Condition> conds, std::vector<std::string> index_col_names,
                      Context *context)
    {
        sm_manager_ = sm_manager;
        context_ = context;
        tab_name_ = std::move(tab_name);
        tab_ = sm_manager_->db_.get_table(tab_name_);
        conds_ = std::move(conds);
        // index_no_ = index_no;
        index_col_names_ = index_col_names;
        index_meta_ = *(tab_.get_index_meta(index_col_names_));
        fh_ = sm_manager_->fhs_.at(tab_name_).get();
        cols_ = tab_.cols;
        len_ = cols_.back().offset + cols_.back().len;
        index_name_ = tab_name_;
        for (auto &col : index_meta_.cols)
            index_name_ += "_" + col.name;
        index_name_ += ".idx";
        std::map<CompOp, CompOp> swap_op = {
            {OP_EQ, OP_EQ},
            {OP_NE, OP_NE},
            {OP_LT, OP_GT},
            {OP_GT, OP_LT},
            {OP_LE, OP_GE},
            {OP_GE, OP_LE},
        };

        for (auto &cond : conds_)
        {
            if (cond.lhs_col.tab_name != tab_name_)
            {
                // lhs is on other table, now rhs must be on this table
                assert(!cond.is_rhs_val && cond.rhs_col.tab_name == tab_name_);
                // swap lhs and rhs
                std::swap(cond.lhs_col, cond.rhs_col);
                cond.op = swap_op.at(cond.op);
            }
        }
        fed_conds_ = conds_;
    }
    static bool compare_type(ColType type1, ColType type2, ColType *type)
    {
        if (type1 == TYPE_INT)
        {
            switch (type2)
            {
            case TYPE_INT:
                *type = TYPE_INT;
                return true;
            case TYPE_FLOAT:
                *type = TYPE_FLOAT;
                return true;
            // case TYPE_BIGINT:
            //     *type = TYPE_BIGINT;
            //     return true;
            default:
                return false;
            }
        }
        if (type1 == TYPE_FLOAT)
        {
            if (type2 == TYPE_INT || type2 == TYPE_FLOAT)
            {
                *type = TYPE_FLOAT;
                return true;
            }
            return false;
        }
        if (type1 == TYPE_STRING)
        {
            if (type2 == TYPE_STRING)
            {
                *type = TYPE_STRING;
                return true;
            }
            return false;
        }
        // if (type1 == TYPE_BIGINT)
        // {
        //     if (type2 == TYPE_INT || type2 == TYPE_BIGINT)
        //     {
        //         *type = TYPE_BIGINT;
        //         return true;
        //     }
        //     else if (type2 == TYPE_FLOAT)
        //     {
        //         *type = TYPE_FLOAT;
        //         return true;
        //     }
        //     return false;
        // }
        // if (type1 == TYPE_DATETIME)
        // {
        //     if (type2 == TYPE_DATETIME)
        //     {
        //         *type = TYPE_DATETIME;
        //         return true;
        //     }
        //     return false;
        // }
        return false;
    }

    static char *tran_Type(char *a, ColType a_type, char *b, ColType b_type)
    {
        if (a_type == b_type)
            return a;
        if (b_type == TYPE_FLOAT)
        {
            if (a_type == TYPE_INT)
                *(float *)b = (float)(*(int *)a);
            // else if (a_type == TYPE_BIGINT)
            //     *(float*) b = (float) (*(int64_t*) a);
        }
        // else if (b_type == TYPE_BIGINT)
        // {
        //     if (a_type == TYPE_INT)
        //         *(int64_t*) b = (int64_t) (*(int*) a);
        // }
        return b;
    }

    static bool fit(RmRecord *record, const std::vector<ColMeta> &cols, std::vector<Condition> &conds)
    {
        // 构建列名到 ColMeta 的映射（避免重复遍历）
        std::unordered_map<std::string, ColMeta> col_map;
        for (const auto &col : cols)
            col_map[col.tab_name + "." + col.name] = col;

        for (auto &cond : conds)
        {
            char *lhs = nullptr;
            char *rhs = nullptr;
            ColType lhs_type, rhs_type;
            int lhs_len = 0, rhs_len = 0;

            // 获取左值信息
            std::string lhs_key = cond.lhs_col.tab_name + "." + cond.lhs_col.col_name;
            auto lhs_it = col_map.find(lhs_key);
            if (lhs_it == col_map.end())
                return false; // 列不存在

            const ColMeta &lhs_col = lhs_it->second;
            lhs = record->data + lhs_col.offset;
            lhs_type = lhs_col.type;
            lhs_len = lhs_col.len;

            // 获取右值信息
            if (cond.is_rhs_val)
            {
                rhs = cond.rhs_val.raw->data;
                rhs_type = cond.rhs_val.type;
                rhs_len = cond.rhs_val.raw->size;
            }
            else
            {
                std::string rhs_key = cond.rhs_col.tab_name + "." + cond.rhs_col.col_name;
                auto rhs_it = col_map.find(rhs_key);
                if (rhs_it == col_map.end())
                    return false; // 列不存在
                const ColMeta &rhs_col = rhs_it->second;
                rhs = record->data + rhs_col.offset;
                rhs_type = rhs_col.type;
                rhs_len = rhs_col.len;
            }

            // 类型兼容性检查
            ColType cmp_type;
            if (!compare_type(lhs_type, rhs_type, &cmp_type))
                throw IncompatibleTypeError(coltype2str(lhs_type), coltype2str(rhs_type));

            // 类型转换（使用动态分配避免栈溢出）
            std::vector<char> lhs_buf(lhs_len), rhs_buf(rhs_len);
            lhs = tran_Type(lhs, lhs_type, lhs_buf.data(), cmp_type);
            rhs = tran_Type(rhs, rhs_type, rhs_buf.data(), cmp_type);

            // 比较
            int cmp = ix_compare(lhs, rhs, cmp_type, lhs_len);

            // 判断操作符
            bool pass = false;
            switch (cond.op)
            {
            case OP_EQ:
                pass = cmp == 0;
                break;
            case OP_NE:
                pass = cmp != 0;
                break;
            case OP_LT:
                pass = cmp < 0;
                break;
            case OP_GT:
                pass = cmp > 0;
                break;
            case OP_LE:
                pass = cmp <= 0;
                break;
            case OP_GE:
                pass = cmp >= 0;
                break;
            default:
                throw InternalError("Unexpected op type");
            }

            if (!pass)
                return false;
        }
        return true;
    }

    static void force_init(char *val, ColType type, int len, bool flag)
    {
        switch (type)
        {
        case TYPE_INT:
        {
            *(int *)val = flag ? INT_MIN : INT_MAX;
            break;
        }
        case TYPE_FLOAT:
            *(float *)val = flag ? -FLT_MAX : FLT_MAX;
            break;
        case TYPE_STRING:
            memset(val, (flag ? 0 : CHAR_MAX), len);
            break;
            // case TYPE_BIGINT:
            //     *(long long *) val = flag ? LLONG_MIN : LLONG_MAX;
            //     break;
            // case TYPE_DATETIME:
            //     memset(val, (flag ? 0 : CHAR_MAX), len);
            //     break;
        }
    }

    void beginTuple() override
    {
        auto ih = sm_manager_->ihs_.at(index_name_).get();
        const size_t num_cols = index_col_names_.size();
        std::vector<bool> lmatched(num_cols, false); // 标记每一列是否被左匹配
        std::vector<bool> rmatched(num_cols, false); // 标记每一列是否被右匹配
        Iid lower = ih->leaf_begin();
        Iid upper = ih->leaf_end();
        char *lKey = new char[index_meta_.col_tot_len], *rKey = new char[index_meta_.col_tot_len];
        int offset[num_cols] = {0};
        for (int i = 1; i < num_cols; i++)
            offset[i] = offset[i - 1] + index_meta_.cols[i - 1].len;
        // 1. 遍历所有过滤条件，尝试填充 lKey 和 rKey
        for (auto &cond : fed_conds_)
        {
            if (!cond.is_rhs_val || cond.op == OP_NE)
                continue;

            const std::string &col_name = cond.lhs_col.col_name;
            // std::cout<<"col_name: "<<col_name<<std::endl;
            auto it = std::find(index_col_names_.begin(), index_col_names_.end(), col_name);
            if (it == index_col_names_.end())
            {
                // std::cout<<"not find"<<std::endl;
                continue;
            }

            size_t idx = std::distance(index_col_names_.begin(), it);
            // std::cout<<"idx: "<<idx<<std::endl;
            auto col = tab_.get_col(col_name);

            // 处理左区间操作符（EQ/GT/GE）
            if (cond.op == OP_EQ || cond.op == OP_GT || cond.op == OP_GE)
            {
                memmove(lKey + offset[idx], cond.rhs_val.raw->data, col->len);
                lmatched[idx] = true;
                // std::cout<<idx<<"被左匹配"<<std::endl;
            }

            // 处理右区间操作符（EQ/LT/LE）
            if (cond.op == OP_EQ || cond.op == OP_LT || cond.op == OP_LE)
            {
                memmove(rKey + offset[idx], cond.rhs_val.raw->data, col->len);
                rmatched[idx] = true;
                // std::cout<<idx<<"被右匹配"<<std::endl;
            }
        }

        // 2. 填充剩余未匹配列的默认值（左边补最小值）
        for (size_t idx = 0; idx < num_cols; ++idx)
        {
            if (lmatched[idx])
            {
                // std::cout<<idx<<"已被左匹配"<<std::endl;
                continue;
            }

            auto col = tab_.get_col(index_col_names_[idx]);
            char *temp = new char[col->len];
            force_init(temp, col->type, col->len, true);
            memmove(lKey + offset[idx], temp, col->len);
            delete[] temp;
        }

        // 3. 填充剩余未匹配列的默认值（右边补最大值）
        for (size_t idx = 0; idx < num_cols; ++idx)
        {
            if (rmatched[idx])
            {
                // std::cout<<idx<<"已被右匹配"<<std::endl;
                continue;
            }

            auto col = tab_.get_col(index_col_names_[idx]);
            char *temp = new char[col->len];
            force_init(temp, col->type, col->len, false);
            memmove(rKey + offset[idx], temp, col->len);
            delete[] temp;
        }
        // 4. 设置索引扫描范围
        lower = ih->lower_bound(lKey);
        upper = ih->upper_bound(rKey);
        // std::cout<<"lower: "<<lower.page_no<<" "<<lower.slot_no<<std::endl;
        // std::cout<<"upper: "<<upper.page_no<<" "<<upper.slot_no<<std::endl;

        delete[] lKey, rKey;

        scan_ = std::make_unique<IxScan>(ih, lower, upper, sm_manager_->get_bpm());

        while (!scan_->is_end())
        {
            rid_ = scan_->rid();
            auto rec = fh_->get_record(rid_, context_);
            if (fit(rec.get(), cols_, fed_conds_))
                break;
            scan_->next();
        }
    }

    void nextTuple() override
    {
        // std::cout << "here we enter the nextTuple" << std::endl;
        scan_->next();
        while (!scan_->is_end())
        {
            // std::cout << "here we enter the nextTuple while" << std::endl;
            rid_ = scan_->rid();
            auto rec = fh_->get_record(rid_, context_);
            if (fit(rec.get(), cols_, fed_conds_))
                break;
            scan_->next(); // 找下一个有record的位置
        }
        // std::cout << "here we exit the nextTuple" << std::endl;
    }

    std::unique_ptr<RmRecord> Next() override
    {
        return fh_->get_record(scan_->rid(), context_);
    }

    Rid &rid() override { return rid_; }

    const std::vector<ColMeta> &cols() const override { return cols_; }

    bool is_end() const override { return scan_->is_end(); }

    size_t tupleLen() const override { return len_; };
};