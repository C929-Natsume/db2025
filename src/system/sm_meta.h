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

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <set>
#include <shared_mutex>

#include "errors.h"
#include "sm_defs.h"

// 为Rid定义哈希函数，使其可以作为unordered_map的键
template <>
struct std::hash<Rid>
{
    size_t operator()(const Rid &rid) const
    {
        return (static_cast<size_t>(rid.page_no) << 32) | static_cast<size_t>(rid.slot_no);
    }
};

/* 字段元数据 */
struct ColMeta
{
    std::string tab_name; // 字段所属表名称
    std::string name;     // 字段名称
    ColType type;         // 字段类型
    int len;              // 字段长度
    int offset;           // 字段位于记录中的偏移量
    bool index;           /** unused */

    friend std::ostream &operator<<(std::ostream &os, const ColMeta &col)
    {
        // ColMeta中有各个基本类型的变量，然后调用重载的这些变量的操作符<<（具体实现逻辑在defs.h）
        return os << col.tab_name << ' ' << col.name << ' ' << col.type << ' ' << col.len << ' ' << col.offset << ' '
                  << col.index;
    }

    friend std::istream &operator>>(std::istream &is, ColMeta &col)
    {
        return is >> col.tab_name >> col.name >> col.type >> col.len >> col.offset >> col.index;
    }

    friend bool operator==(const ColMeta &lhs, const ColMeta &rhs)
    {
        return lhs.tab_name == rhs.tab_name &&
               lhs.name == rhs.name &&
               lhs.type == rhs.type &&
               lhs.len == rhs.len &&
               lhs.offset == rhs.offset &&
               lhs.index == rhs.index;
    }
};

/* 索引元数据 */
struct IndexMeta
{
    std::string tab_name;      // 索引所属表名称
    int col_tot_len;           // 索引字段长度总和
    int col_num;               // 索引字段数量
    std::vector<ColMeta> cols; // 索引包含的字段

    friend std::ostream &operator<<(std::ostream &os, const IndexMeta &index)
    {
        os << index.tab_name << " " << index.col_tot_len << " " << index.col_num;
        for (auto &col : index.cols)
        {
            os << "\n"
               << col;
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, IndexMeta &index)
    {
        is >> index.tab_name >> index.col_tot_len >> index.col_num;
        for (int i = 0; i < index.col_num; ++i)
        {
            ColMeta col;
            is >> col;
            index.cols.push_back(col);
        }
        return is;
    }

    bool Match_index(std::vector<Condition> &conditions)
    {
        std::vector<Condition> new_conds;

        for (auto &col : cols)
        {
            auto counts = std::count_if(conditions.begin(), conditions.end(), [&col](Condition &cond)
                                        { return cond.lhs_col.col_name == col.name; });
            if (counts != 1)
                break;

            auto it = std::find_if(conditions.begin(), conditions.end(), [&col](Condition &cond)
                                   { return cond.lhs_col.col_name == col.name; });
            new_conds.push_back(*it);
        }

        if (new_conds.size() == conditions.size())
        {
            conditions = new_conds;
            return true;
        }
        return false;
    }
};

/* 表元数据 */
struct TabMeta
{
    std::string name;               // 表名称
    std::vector<ColMeta> cols;      // 表包含的字段
    std::vector<IndexMeta> indexes; // 表上建立的索引

    TabMeta() {}

    TabMeta(const TabMeta &other)
    {
        name = other.name;
        for (auto col : other.cols)
            cols.push_back(col);
    }

    /* 判断当前表中是否存在名为col_name的字段 */
    bool is_col(const std::string &col_name) const
    {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col)
                                { return col.name == col_name; });
        return pos != cols.end();
    }

    /* 判断当前表上是否建有指定索引，索引包含的字段为col_names */
    bool is_index(const std::vector<std::string> &col_names) const
    {
        for (auto &index : indexes)
        {
            if (index.col_num == col_names.size())
            {
                size_t i = 0;
                for (; i < index.col_num; ++i)
                {
                    if (index.cols[i].name.compare(col_names[i]) != 0)
                        break;
                }
                if (i == index.col_num)
                    return true;
            }
        }

        return false;
    }

    bool Single_index(const std::vector<Condition> &conditions, std::vector<std::string> &index_col_names)
    {
        if (conditions.size() == 1)
        {
            index_col_names.push_back(conditions[0].lhs_col.col_name);
            return is_index(index_col_names);
        }

        std::set<std::pair<CompOp, CompOp>> set = {{OP_LE, OP_GE}, {OP_LE, OP_GT}, {OP_LT, OP_GT}, {OP_LT, OP_GE}, {OP_GE, OP_LE}, {OP_GE, OP_LT}, {OP_GT, OP_LE}, {OP_GT, OP_LT}};

        if (conditions.size() == 2)
        {
            auto pairs = std::make_pair(conditions[0].op, conditions[1].op);

            if (set.find(pairs) != set.end())
            {
                index_col_names.push_back(conditions[0].lhs_col.col_name);
                return is_index(index_col_names);
            }
            return false;
        }

        return false;
    }

    std::vector<std::string> Multiple_index(std::vector<Condition> &conditions)
    {
        int max_match_num = IX_MAX_COL_LEN + 1;
        std::vector<std::string> result;
        result.clear();
        IndexMeta meta;

        for (auto &index : indexes)
            if (index.col_num < max_match_num && index.Match_index(conditions))
            {
                max_match_num = index.col_num;
                meta = index;
            }

        if (max_match_num != IX_MAX_COL_LEN + 1)
            for (auto &col : meta.cols)
                result.push_back(col.name);
        return result;
    }

    /* 根据字段名称集合获取索引元数据 */
    std::vector<IndexMeta>::iterator get_index_meta(const std::vector<std::string> &col_names)
    {
        for (auto index = indexes.begin(); index != indexes.end(); ++index)
        {
            if ((*index).col_num != col_names.size())
                continue;
            auto &index_cols = (*index).cols;
            size_t i = 0;
            for (; i < col_names.size(); ++i)
            {
                if (index_cols[i].name.compare(col_names[i]) != 0)
                    break;
            }
            if (i == col_names.size())
                return index;
        }
        throw IndexNotFoundError(name, col_names);
    }

    /* 根据字段名称获取字段元数据 */
    std::vector<ColMeta>::iterator get_col(const std::string &col_name)
    {
        auto pos = std::find_if(cols.begin(), cols.end(), [&](const ColMeta &col)
                                { return col.name == col_name; });
        if (pos == cols.end())
        {
            throw ColumnNotFoundError(col_name);
        }
        return pos;
    }

    friend std::ostream &operator<<(std::ostream &os, const TabMeta &tab)
    {
        os << tab.name << '\n'
           << tab.cols.size() << '\n';
        for (auto &col : tab.cols)
        {
            os << col << '\n'; // col是ColMeta类型，然后调用重载的ColMeta的操作符<<
        }
        os << tab.indexes.size() << "\n";
        for (auto &index : tab.indexes)
        {
            os << index << "\n";
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, TabMeta &tab)
    {
        size_t n;
        is >> tab.name >> n;
        for (size_t i = 0; i < n; i++)
        {
            ColMeta col;
            is >> col;
            tab.cols.push_back(col);
        }
        is >> n;
        for (size_t i = 0; i < n; ++i)
        {
            IndexMeta index;
            is >> index;
            tab.indexes.push_back(index);
        }
        return is;
    }
};

// 注意重载了操作符 << 和 >>，这需要更底层同样重载TabMeta、ColMeta的操作符 << 和 >>
/* 数据库元数据 */
class DbMeta
{
    friend class SmManager;

private:
    std::string name_;                    // 数据库名称
    std::map<std::string, TabMeta> tabs_; // 数据库中包含的表
    std::shared_mutex tuple_metas_mutex_; // 保护tuple_metas的互斥锁

    bool is_close_ = false; // 是否正常关闭数据库
public:
    std::unordered_map<Rid, TupleMeta> tuple_metas;

public:
    // DbMeta(std::string name) : name_(name) {}
    bool get_close() const { return is_close_; }
    void set_close(bool is_close) { is_close_ = is_close; }

    /* 判断数据库中是否存在指定名称的表 */
    bool is_table(const std::string &tab_name) const { return tabs_.find(tab_name) != tabs_.end(); }

    void SetTabMeta(const std::string &tab_name, const TabMeta &meta)
    {
        tabs_[tab_name] = meta;
    }

    void SetTupleMeta(const Rid &rid, const TupleMeta &meta)
    {
        std::unique_lock<std::shared_mutex> lock(tuple_metas_mutex_);
        tuple_metas[rid] = meta;
    }

    /* 获取指定名称表的元数据 */
    TabMeta &get_table(const std::string &tab_name)
    {
        auto pos = tabs_.find(tab_name);
        if (pos == tabs_.end())
        {
            throw TableNotFoundError(tab_name);
        }

        return pos->second;
    }

    TupleMeta &get_tuple_meta(const Rid &rid)
    {
        std::shared_lock<std::shared_mutex> lock(tuple_metas_mutex_);
        auto pos = tuple_metas.find(rid);
        if (pos == tuple_metas.end())
        {
            std::cerr << "TupleMeta not found for Rid: (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;
            throw IndexEntryNotFoundError();
        }
        return pos->second;
    }

    // 原子性地检查并更新元数据，防止TOCTTOU问题
    bool atomic_check_and_update_tuple_meta(const Rid &rid, const TupleMeta &expected_meta, const TupleMeta &new_meta)
    {
        std::unique_lock<std::shared_mutex> lock(tuple_metas_mutex_);
        auto pos = tuple_metas.find(rid);
        if (pos == tuple_metas.end())
        {
            return false;
        }

        // 检查元数据是否与预期的一致
        if (pos->second.ts_ != expected_meta.ts_ || pos->second.is_deleted_ != expected_meta.is_deleted_ || pos->second.is_inserting_ != expected_meta.is_inserting_)
        {
            return false;
        }

        // 更新元数据
        tuple_metas[rid] = new_meta;
        return true;
    }

    // 重载操作符 <<
    friend std::ostream &operator<<(std::ostream &os, const DbMeta &db_meta)
    {
        os << db_meta.name_ << '\n'
           << db_meta.is_close_ << '\n'
           << db_meta.tabs_.size() << '\n';
        for (auto &entry : db_meta.tabs_)
        {
            os << entry.second << '\n';
        }

        // 序列化tuple_metas
        os << db_meta.tuple_metas.size() << '\n';
        for (const auto &entry : db_meta.tuple_metas)
        {
            const Rid &rid = entry.first;
            const TupleMeta &meta = entry.second;
            os << rid.page_no << ' ' << rid.slot_no << ' '
               << meta.ts_ << ' ' << meta.is_deleted_ << ' ' << meta.is_inserting_ << '\n';
        }
        return os;
    }

    friend std::istream &operator>>(std::istream &is, DbMeta &db_meta)
    {
        size_t n;

        is >> db_meta.name_;
        std::cout << "Load database name: " << db_meta.name_ << std::endl;
        is >> db_meta.is_close_;
        std::cout << "Database is_close: " << db_meta.is_close_ << std::endl;
        is >> n;
        std::cout << "Loading " << n << " tables." << std::endl;
        for (size_t i = 0; i < n; i++)
        {
            TabMeta tab;
            is >> tab;
            db_meta.tabs_[tab.name] = tab;
            std::cout << "Loaded table: " << tab.name << std::endl;
        }

        size_t tuple_meta_count;
        is >> tuple_meta_count;
        std::cout << "Loading " << tuple_meta_count << " tuple metas." << std::endl;
        for (size_t i = 0; i < tuple_meta_count; i++)
        {
            Rid rid;
            TupleMeta meta;
            is >> rid.page_no >> rid.slot_no >> meta.ts_ >> meta.is_deleted_ >> meta.is_inserting_;
            std::cout << "Loaded tuple meta for Rid: (" << rid.page_no << ", " << rid.slot_no << ") with ts: " << meta.ts_ << ", is_deleted: " << meta.is_deleted_ << ", is_inserting: " << meta.is_inserting_ << std::endl;
            db_meta.tuple_metas[rid] = meta;
        }
        return is;
    }
};
