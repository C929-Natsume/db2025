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
    // 情况1: 撤销日志为空且元组没有被删除
    if (undo_logs.empty()) 
    {
        if (!base_meta.is_deleted_) 
        {
            // 直接返回基础元组的副本
            auto result_record = std::make_unique<RmRecord>(base_tuple.size);
            memcpy(result_record->data, base_tuple.data, base_tuple.size);
            return std::move(*result_record);
        } 
        else {
            // 基础元组被删除，无法重建
            return std::nullopt;
        }
    }

    // 情况2: 撤销日志不为空
    // 检查最后一个撤销日志是否被废弃
    const auto& last_undo_log = undo_logs.back();
    if (last_undo_log.is_deleted_) {
        // 最后一个撤销日志已被废弃，无法重建
        return std::nullopt;
    }

    auto reconstructed_record = std::make_unique<RmRecord>(base_tuple.size);
    memcpy(reconstructed_record->data, base_tuple.data, base_tuple.size);
    
    // 从最新到最旧地应用撤销日志来重构元组
    // 注意：撤销日志应该按照从新到旧的顺序排列
    for(const auto& undo_log : undo_logs) 
    {        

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
    if((tuple_ts>= TXN_START_ID && tuple_ts-TXN_START_ID != txn->get_transaction_id())|| (tuple_ts > txn->get_read_ts()&& tuple_ts<TXN_START_ID))
        return true;
}


// // 获取元组锁，防止TOCTTOU问题
// inline auto GetTupleLock(Rid rid, TransactionManager* txn_mgr, Transaction* txn) -> bool
// {
//     // 使用in_progress_字段实现行级锁
//     return txn_mgr->UpdateVersionLink(
//         rid, 
//         txn_mgr->GetVersionLink(rid), 
//         [txn](std::optional<VersionUndoLink> link) {
//             // 检查link是否正在被其他事务使用
//             if (link.has_value() && link->in_progress_) {
//                 return false; // 已被其他事务锁定
//             }
//             return true; // 可以获取锁
//         }
//     );
// }

// // 设置元组锁状态
// inline void SetTupleLock(Rid rid, bool lock_state, TransactionManager* txn_mgr, Transaction* txn)
// {
//     auto current_link = txn_mgr->GetVersionLink(rid);
//     VersionUndoLink new_link;
//     if (current_link.has_value()) {
//         new_link = *current_link;
//     }
//     new_link.in_progress_ = lock_state;
//     txn_mgr->UpdateVersionLink(rid, new_link);
// }