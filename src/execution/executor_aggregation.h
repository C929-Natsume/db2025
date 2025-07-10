#pragma once
#include "execution_defs.h"
#include "execution_manager.h"
#include "executor_abstract.h"
#include "index/ix.h"
#include "system/sm.h"
#include <cassert>

class AggregationExecutor : public AbstractExecutor {
private:
    struct Key
    {
        std::vector<Value> group_by_values;

        friend bool operator == (const Key&x,const Key&y ) 
        {
            std::cout<<"开始比较"<<std::endl;
            if(x.group_by_values[0].type == TYPE_INT) std::cout<<x.group_by_values[0].int_val<<std::endl;
            if(x.group_by_values[0].type == TYPE_FLOAT) std::cout<<x.group_by_values[0].float_val<<std::endl;
            if(y.group_by_values[0].type == TYPE_INT) std::cout<<y.group_by_values[0].int_val<<std::endl;
            if(y.group_by_values[0].type == TYPE_FLOAT) std::cout<<y.group_by_values[0].float_val<<std::endl;
            if(x.group_by_values.size() != y.group_by_values.size()) return false;
            for(int i = 0;i < x.group_by_values.size();i++)
                if(Value::Cmp(x.group_by_values[i],y.group_by_values[i],OP_NE)) return false;
            return true;
        }
    };

    struct value
    {
        std::vector<Value> aggr_values;
        std::vector<Value> havings_values;
        int count;
    };

    struct key_to_hash
    {
        std::size_t operator()(const Key&x) const
        {
            std::string s; 
            for(auto &x:x.group_by_values)
                s += x.raw->data;
            return std::hash<std::string>()(s);
        }
    };

    struct equal_to_hash
    {
        bool operator()(const Key&x,const Key&y ) const
        {
            return x == y;
        }
    };
    
    std::unique_ptr<AbstractExecutor> prev_;
    std::vector<ColMeta> aggr_cols_;
    std::vector<AggrType> aggr_types_;
    std::vector<ColMeta> group_by_cols_;
    std::vector<ColMeta> cols_;
    std::vector<aggr_conds> having_conds_;
    std::vector<ColMeta> having_cols_;
    std::unordered_multimap<Key,value,key_to_hash,equal_to_hash> hash_table_;
    std::unordered_multimap<Key,value,key_to_hash,equal_to_hash>::iterator it_;
    int len_;

public:
    AggregationExecutor(std::unique_ptr<AbstractExecutor> prev,const std::vector<Aggr> aggr_cols,
    const std::vector<TabCol> group_by_cols,const std::vector<aggr_conds> having_conds)
    {
        prev_ = std::move(prev);
        having_conds_ = having_conds;
        len_ = 0;
        for(auto &col:aggr_cols)
        {
            if(col.type == AGGR_COUNT_ALL)
            {
                ColMeta aggrmeta =
                {
                    .tab_name = "",
                    .name = col.name,
                    .type = TYPE_INT,
                    .len = 4,
                    .offset = len_
                };
                len_ += aggrmeta.len;
                aggr_types_.push_back(col.type);
                aggr_cols_.emplace_back();
                cols_.push_back(aggrmeta);
                continue;
            }
            aggr_types_.push_back(col.type);
            auto idx = prev_->get_col(prev_->cols(),col.col);
            aggr_cols_.push_back(*idx);   
            
            auto aggr_col_meta =*idx;
            aggr_col_meta.name = col.name;
            aggr_col_meta.tab_name = "";  
            aggr_col_meta.offset = len_; 
            if(col.type == AGGR_COUNT_col)
            {
                aggr_col_meta.type = TYPE_INT;
                aggr_col_meta.len = 4;
            }
            if(col.type == AGGR_AVG)
            {
                aggr_col_meta.type = TYPE_FLOAT;
                aggr_col_meta.len = 4;
            }
            len_ += aggr_col_meta.len;
            cols_.push_back(aggr_col_meta);
        }
        for(auto &col:group_by_cols)
        {
            auto idx = prev_->get_col(prev_->cols(),col);
            group_by_cols_.push_back(*idx);
            auto group_col_meta = *idx;
            group_col_meta.offset = len_;
            len_ += group_col_meta.len;
            cols_.push_back(group_col_meta);
        }
        for(auto &cond:having_conds)
        { 
            auto aggr = cond.lhs;
            if(aggr.type == AGGR_COUNT_ALL)
            {
                having_cols_.emplace_back();
                continue;
            }
            auto idx = prev_->get_col(prev_->cols(),aggr.col);
            having_cols_.push_back(*idx);
        }
    }

    void init_key(Key* key,const RmRecord *record)
    {
        for(auto &col:group_by_cols_)
        {
            std::cout<<"开始初始化key"<<std::endl;
            Value val;
            val.type = col.type;
            auto size = col.len;
            auto offset = col.offset;
            char *buf = new char[size];
            val.init_raw(size);
            memcpy(buf, record->data + offset, size);
            memcpy(val.raw->data, buf, size);
            if(col.type == TYPE_INT)
                val.int_val = *(int*)buf;
            else if(col.type == TYPE_FLOAT)
                val.float_val = *(float*)buf;
            else if(col.type == TYPE_STRING)
                val.str_val = std::string(buf);
            key->group_by_values.push_back(val);
        }
    }

    void init_value(value *val,const RmRecord *record)
    { 
        std::cout<<"初始化value"<<std::endl;
        if(record==nullptr)
        {
            for(auto &col:aggr_cols_)
            {
                Value new_val;
                new_val.type = TYPE_INT;
                new_val.int_val = 0;
                val->aggr_values.push_back(new_val);
            }
            return;
        }

        for(int i =0;i<aggr_cols_.size();i++)
        {
            Value new_val;
            if(aggr_types_[i] == AGGR_COUNT_ALL)
            {
                std::cout<<"初始化时第"<<i<<"列类型为AGGR_COUNT_ALL"<<std::endl;
                new_val.type = TYPE_INT;
                new_val.int_val = 1;
                std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                val->aggr_values.push_back(new_val);
                continue;
            }
            new_val.type = aggr_cols_[i].type;
            auto size = aggr_cols_[i].len;
            auto offset = aggr_cols_[i].offset;
            char *buf = new char[size];
            memcpy(buf, record->data + offset, size);
            switch(aggr_types_[i])
            {
                case AGGR_COUNT_col: 
                {
                    std::cout<<"初始化时第"<<i<<"列类型为AGGR_COUNT_col"<<std::endl;
                    new_val.type = TYPE_INT;
                    new_val.int_val = 1;
                    std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                    break;  
                }
                case AGGR_SUM: case AGGR_MAX: case AGGR_MIN:
                {
                    if(aggr_cols_[i].type == TYPE_INT)
                    {
                        new_val.type = TYPE_INT;
                        new_val.int_val = *(int *)buf;
                        std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                    }
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                    {
                        new_val.type = TYPE_FLOAT;
                        new_val.float_val = *(float *)buf;
                        std::cout<<"初始化时第"<<i<<"列值为"<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_AVG:
                {
                    new_val.type = TYPE_FLOAT;
                    if(aggr_cols_[i].type == TYPE_INT)
                        new_val.float_val = static_cast<float>(*(int *)buf);
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                        new_val.float_val = *(float *)buf;
                    std::cout<<"初始化时第"<<i<<"列值为"<<new_val.float_val<<std::endl;
                    break;
                }
                default:break;
            }
            val->aggr_values.push_back(new_val);
        }

        for(int i=0;i<having_cols_.size();i++)
        {
            Value new_val;
            auto having_aggr=having_conds_[i].lhs;
            if(having_aggr.type == AGGR_COUNT_ALL)
            {
                std::cout<<"初始化时第"<<i<<"列类型为AGGR_COUNT_ALL"<<std::endl;
                new_val.type = TYPE_INT;
                new_val.int_val = 1;
                val->havings_values.push_back(new_val);
                std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                continue;
            }
            new_val.type = having_cols_[i].type;
            auto size = having_cols_[i].len;
            auto offset = having_cols_[i].offset;
            char *buf = new char[size];
            memcpy(buf, record->data + offset, size);
            switch(having_aggr.type)
            {
                case AGGR_COUNT_col: 
                {
                    std::cout<<"初始化时第"<<i<<"列类型为AGGR_COUNT_col"<<std::endl;
                    new_val.type = TYPE_INT;
                    new_val.int_val = 1;
                    std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                    break;  
                }
                case AGGR_SUM: case AGGR_MAX: case AGGR_MIN:
                {
                    if(having_cols_[i].type == TYPE_INT)
                    {
                        new_val.type = TYPE_INT;
                        new_val.int_val = *(int *)buf;
                        std::cout<<"初始化时第"<<i<<"列值为"<<new_val.int_val<<std::endl;
                    }
                    else if(having_cols_[i].type == TYPE_FLOAT)
                    {
                        new_val.type = TYPE_FLOAT;
                        new_val.float_val = *(float *)buf;
                        std::cout<<"初始化时第"<<i<<"列值为"<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_AVG:
                {
                    new_val.type = TYPE_FLOAT;
                    if(having_cols_[i].type == TYPE_INT)
                        new_val.float_val = static_cast<float>(*(int *)buf);
                    else if(having_cols_[i].type == TYPE_FLOAT)
                        new_val.float_val = *(float *)buf;
                    std::cout<<"初始化时第"<<i<<"列值为"<<new_val.float_val<<std::endl;
                    break;
                }
                default:break;
            }
            val->havings_values.push_back(new_val);
        }
        val->count = 1;
    }

    void update_value(value *val,const RmRecord *record)
    {
        std::cout<<"begin update_value"<<std::endl;
        std::cout<<"更新前元组数量为："<<val->count<<std::endl;
        val->count++;
        std::cout<<"更新后元组数量为："<<val->count<<std::endl;
        for(int i=0;i<aggr_cols_.size();i++)
        {
            std::cout<<"更新前第"<<i<<"列的值为："<<val->aggr_values[i].int_val<<std::endl;
            Value new_val=val->aggr_values[i];
            auto size = aggr_cols_[i].len;
            auto offset = aggr_cols_[i].offset;
            char* buf = new char[size];
            memcpy(buf, record->data + offset, size);
            switch (aggr_types_[i])
            {
                case AGGR_COUNT_col:case AGGR_COUNT_ALL: 
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_COUNT_ALL"<<std::endl;
                    new_val.int_val++;
                    break;  
                }
                case AGGR_SUM:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_SUM"<<std::endl;
                    if(aggr_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val += *(int *)buf;
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val += *(float *)buf;
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_MAX:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_MAX"<<std::endl;
                    if(aggr_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val = std::max(new_val.int_val, *(int *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val = std::max(new_val.float_val, *(float *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_MIN:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_MIN"<<std::endl;
                    if(aggr_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val = std::min(new_val.int_val, *(int *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val = std::min(new_val.float_val, *(float *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_AVG:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_AVG"<<std::endl;
                    std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    float sum = new_val.float_val*(val->count-1);
                    if(aggr_cols_[i].type == TYPE_INT)
                        sum+=static_cast<float>(*(int *)buf);
                    else if(aggr_cols_[i].type == TYPE_FLOAT)
                        sum += *(float *)buf;
                    new_val.float_val = sum/val->count;
                    std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    break;
                }
                default:break;
            }
            val->aggr_values[i] = new_val;
            std::cout<<"更新后第"<<i<<"列的值为："<<val->aggr_values[i].int_val<<std::endl;
        }

        for(int i=0;i<having_cols_.size();i++)
        {
            Value new_val=val->havings_values[i];
            auto size = having_cols_[i].len;
            auto offset = having_cols_[i].offset;
            char* buf = new char[size];
            memcpy(buf, record->data + offset, size);
            switch (having_conds_[i].lhs.type)
            {
                case AGGR_COUNT_col:case AGGR_COUNT_ALL: 
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_COUNT_ALL||AGGR_COUNT_col"<<std::endl;
                    std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    new_val.int_val++;
                    std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    break;  
                }
                case AGGR_SUM:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_SUM"<<std::endl;
                    if(having_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val += *(int *)buf;
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(having_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val += *(float *)buf;
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_MAX:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_MAX"<<std::endl;
                    if(having_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val = std::max(new_val.int_val, *(int *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(having_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val = std::max(new_val.float_val, *(float *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_MIN:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_MIN"<<std::endl;
                    if(having_cols_[i].type == TYPE_INT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                        new_val.int_val = std::min(new_val.int_val, *(int *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.int_val<<std::endl;
                    }
                    else if(having_cols_[i].type == TYPE_FLOAT)
                    {
                        std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                        new_val.float_val = std::min(new_val.float_val,*(float *)buf);
                        std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    }
                    break;
                }
                case AGGR_AVG:
                {
                    std::cout<<"第"<<i<<"列的类型为:AGGR_AVG"<<std::endl;
                    std::cout<<"更新前第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    float sum = new_val.float_val*(val->count-1);
                    if(having_cols_[i].type == TYPE_INT)
                        sum += static_cast<float>(*(int *)buf);
                    else if(having_cols_[i].type == TYPE_FLOAT)
                        sum += *(float *)buf;
                    new_val.float_val = sum/val->count;
                    std::cout<<"更新后第"<<i<<"列的值为："<<new_val.float_val<<std::endl;
                    break;
                }
                default:break;
            }
            val->havings_values[i] = new_val;
        }
    }

    bool only_count() 
    {
        for (auto& type: aggr_types_) {
            if (type != AGGR_COUNT_ALL && type != AGGR_COUNT_col) 
                return false;
        }
        return !aggr_types_.empty();
    }

    bool judge_having(std::vector<Value>& havings_values) 
    {
        for (int i = 0; i < havings_values.size(); i++) 
            if (!Value::Cmp(havings_values[i], having_conds_[i].rhs, having_conds_[i].op)) 
                return false;
        return true;
    }
    void beginTuple() override 
    {
        std::cout<<"start aggregation begintuple"<<std::endl;
        for (prev_->beginTuple(); !prev_->is_end(); prev_->nextTuple()) 
        {
            auto record = prev_->Next();
            Key key;
            init_key(&key,record.get());
            if (hash_table_.count(key) == 0) 
            {
                std::cout<<"hash_table_内没有 初始化插入"<<std::endl;
                value val;
                init_value(&val,record.get());
                hash_table_.insert(std::make_pair(key, val));
            }
            else if (hash_table_.count(key) == 1) 
            {
                auto it = hash_table_.find(key);
                if (it->first == key)
                {
                    std::cout<<"hash_table_内已有插入"<<std::endl;
                    update_value(&it->second,record.get());
                    std::cout<<"update value"<<std::endl;
                } 
                else 
                {
                    value val;
                    init_value(&val,record.get());
                    hash_table_.insert(std::make_pair(key, val));
                    std::cout << "Hash conflict\n";
                }
            }
            else 
            {
                std::cout<<"hash find大于1"<<std::endl;
                auto range = hash_table_.equal_range(key);
                std::cout << "Hash conflict\n";
                for (auto it = range.first; it != range.second; it++) 
                {
                    if (it->first == key) 
                        update_value(&it->second,record.get());
                }
            }
        }

        std::vector<Key> delete_keys;
        for (auto it = hash_table_.begin(); it != hash_table_.end(); it++) 
        {
            if (!judge_having(it->second.havings_values)) 
                delete_keys.push_back(it->first);
        }

        for (auto& key: delete_keys) 
            hash_table_.erase(key);

        if (hash_table_.empty() && group_by_cols_.empty() && only_count()) 
        {
            RmRecord record;
            Key key;
            value val;
            init_key(&key,&record);
            init_value(&val,nullptr);
            hash_table_.insert(std::make_pair(key, val));
        }
        it_ = hash_table_.begin();
    }

    void nextTuple() override 
    {
        it_++; 
    }

    std::unique_ptr<RmRecord> Next() override
    {
        auto key = it_->first;
        auto val = it_->second;
        RmRecord record(len_);
        for (int i = 0; i < aggr_cols_.size(); i++) 
        {
            auto size = cols_[i].len;
            auto offset = cols_[i].offset;
            val.aggr_values[i].init_raw(size);
            auto new_data = val.aggr_values[i].raw->data;
            memcpy(record.data + offset, new_data, size);
        }

        for (int i = aggr_cols_.size(), j = 0; i < cols_.size(); i++, j++) 
        {
            auto size = cols_[i].len;
            auto offset = cols_[i].offset;
            auto new_data = key.group_by_values[j].raw->data;
            memcpy(record.data + offset, new_data, size);
        }

        return std::make_unique<RmRecord>(record);
    }

    bool is_end() const override 
    {
        return it_ == hash_table_.end();
    }

    const std::vector<ColMeta> &cols() const override 
    {
        return cols_;
    }

    size_t tupleLen() const override {
        return len_;
    }
    Rid &rid() override { return _abstract_rid; }
};