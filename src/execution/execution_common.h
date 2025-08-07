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

#include <vector>
#include <optional>


#include "transaction/transaction.h"
#include "transaction/transaction_manager.h"
#include "common/common.h"

inline auto ReconstructTuple(const TabMeta *schema, const RmRecord &base_tuple, const TupleMeta &base_meta,
                      const std::vector<UndoLog> &undo_logs) -> std::optional<RmRecord>
{
    if (base_meta.is_deleted_) 
        return std::nullopt;

    auto reconstructed_record = std::make_unique<RmRecord>(base_tuple.size);
    memcpy(reconstructed_record->data, base_tuple.data, base_tuple.size);
    
    // 从最新到最旧地应用撤销日志来重构元组
    // 注意：撤销日志应该按照从新到旧的顺序排列
    for(const auto& undo_log : undo_logs) 
    {
        // 如果该版本是删除操作，说明在该时间点记录不存在
        if (undo_log.is_deleted_) 
            return std::nullopt;  // 返回空，表示记录不存在
        

        // 遍历所有字段，如果字段被修改则恢复其值
        for (size_t i = 0; i < schema->cols.size() && i < undo_log.modified_fields_.size(); ++i) 
        {
            // 如果该字段在当前撤销日志中被修改
            if (i < undo_log.modified_fields_.size() && undo_log.modified_fields_[i]) 
            {
                const auto& col = schema->cols[i];
                const auto& value = undo_log.tuple_[i];
                
                // 根据字段类型恢复值
                switch (col.type) 
                {
                    case TYPE_INT:
                        memcpy(reconstructed_record->data + col.offset, &value.int_val, sizeof(int));
                        break;
                    case TYPE_FLOAT:
                        memcpy(reconstructed_record->data + col.offset, &value.float_val, sizeof(float));
                        break;
                    case TYPE_STRING:
                        memcpy(reconstructed_record->data + col.offset, value.str_val.c_str(), 
                               std::min(static_cast<size_t>(col.len), value.str_val.length()));
                        break;
                    default:
                        // 其他类型不处理
                        break;
                }
            }
        }
    }
    
    return std::move(*reconstructed_record);

}
                      


inline auto IsWriteWriteConflict(timestamp_t tuple_ts, Transaction *txn) -> bool
{
        if(tuple_ts == 1000000000)
        {
            std::cout<<"当前想要写入的元组最新版本还未提交"<<std::endl;
            return true;
        } 
        else
        {
            if(txn->get_read_ts()<tuple_ts)
            {
                std::cout<<"当前事务的读时间戳小于元组最新版本时间戳"<<std::endl;
            }
            else return false;
        }
}
