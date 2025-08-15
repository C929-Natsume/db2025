/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "transaction_manager.h"
#include "record/rm_file_handle.h"
#include "system/sm_manager.h"

// 全局变量
std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};

/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
// Transaction *TransactionManager::begin(Transaction *txn, LogManager *log_manager)
// {
//     // Todo:
//     std::scoped_lock lock(latch_);
//     // 1. 判断传入事务参数是否为空指针
//     // 2. 如果为空指针，创建新事务
//     if (txn == nullptr)
//     {
//         txn = new Transaction(next_txn_id_++);
//     }
//     // 3. 把开始事务加入到全局事务表中
//     txn->set_start_ts(next_timestamp_++);
//     txn_map.emplace(txn->get_transaction_id(), txn);

//     // 日志记录开始事务
//     BeginLogRecord *begin_log = new BeginLogRecord(txn->get_transaction_id());
//     log_manager->add_log_to_buffer(begin_log);
//     txn->set_prev_lsn(begin_log->lsn_);
//     delete begin_log;

//     // 4. 返回当前事务指针
//     return txn;
//     // 如果需要支持MVCC请在上述过程中添加代码
// }

Transaction *TransactionManager::begin(Transaction *txn, LogManager *log_manager)
{
    // Todo:
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    // 3. 把开始事务加入到全局事务表中
    // 4. 返回当前事务指针

    std::scoped_lock lock(latch_);

    if (txn == nullptr)
    {
        txn = new Transaction(next_txn_id_, IsolationLevel::SERIALIZABLE);
        next_txn_id_++;

        // 并发控制
        // ConcurrencyMode mode = ConcurrencyMode::BASIC_TO;
        // set_concurrency_mode(mode);
    }
    txn->set_start_ts(next_timestamp_);
    next_timestamp_++;

    txn_map.emplace(txn->get_transaction_id(), txn);

    BeginLogRecord *bg_log_record = new BeginLogRecord(txn->get_transaction_id());
    bg_log_record->prev_lsn_ = txn->get_prev_lsn();
    // 添加日志记录到日志缓冲区中，并返回日志记录号
    txn->set_prev_lsn(log_manager->add_log_to_buffer(bg_log_record));

    delete bg_log_record;
    return txn;
}

/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction *txn, LogManager *log_manager)
{
    // Todo:
    std::scoped_lock lock(latch_);
    if (txn == nullptr)
    {
        return;
    }
    // 1. 如果存在未提交的写操作，提交所有的写操作
    auto w_recs = txn->get_write_set();
    while (w_recs->size() > 0)
    {
        auto rec = w_recs->back();
        w_recs->pop_back();
        delete rec;
    }

    // 2. 释放所有锁
    auto locks = txn->get_lock_set();
    for (auto &lock : *locks.get())
    {
        lock_manager_->unlock(txn, lock);
    }

    // 3. 释放事务相关资源，eg.锁集
    w_recs->clear();
    locks->clear();

    // 4. 把事务日志刷入磁盘中
    CommitLogRecord *commit_log = new CommitLogRecord(txn->get_transaction_id(), txn->get_prev_lsn());
    log_manager->add_log_to_buffer(commit_log);
    txn->set_prev_lsn(commit_log->lsn_);
    log_manager->flush_log_to_disk();
    delete commit_log;

    // 5. 更新事务状态
    if (txn->get_txn_mode())
    {
        txn->set_state(TransactionState::COMMITTED);
    }
    // txn->set_state(TransactionState::COMMITTED);
    // 如果需要支持MVCC请在上述过程中添加代码
}

/**
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    // Todo:
    std::scoped_lock lock(latch_);
    if (txn == nullptr)
    {
        return;
    }
    // 1. 回滚所有写操作
    auto w_recs = txn->get_write_set();
    while (w_recs->size() > 0)
    {
        auto rec = w_recs->back();

        auto tab_name = rec->GetTableName();
        auto rid = rec->GetRid();
        auto context = std::make_shared<Context>(lock_manager_, log_manager, txn);
        auto tab_meta = sm_manager_->db_.get_table(tab_name);

        // 根据具体的写操作类型进行回滚处理
        if (rec->GetWriteType() == WType::INSERT_TUPLE)
        {
            auto del_rec = sm_manager_->fhs_.at(tab_name).get()->get_record(rid, context.get());
            // 删除索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_meta.name, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int i = 0; i < index.cols.size(); i++)
                {
                    memcpy(key + offset, del_rec->data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->delete_entry(key, txn);
            }

            // 删除记录
            sm_manager_->fhs_.at(tab_name).get()->delete_record(rid, context.get());
            // 写日志
            DeleteLogRecord *delete_log = new DeleteLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), *del_rec.get(), rid, tab_name);
            log_manager->add_log_to_buffer(delete_log);
            txn->set_prev_lsn(delete_log->lsn_);
            delete delete_log;
        }
        else if (rec->GetWriteType() == WType::DELETE_TUPLE)
        {
            auto insert_rec = rec->GetRecord();

            // 恢复记录
            sm_manager_->fhs_.at(tab_name).get()->insert_record(rid, insert_rec.data);
            // 恢复索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char key[index.col_tot_len];
                int offset = 0;
                for (int j = 0; j < index.col_num; j++)
                {
                    memcpy(key + offset, insert_rec.data + index.cols[j].offset, index.cols[j].len);
                    offset += index.cols[j].len;
                }
                if (!ih->unique_check(key, txn))
                    throw UniqueCheckError();
            }
            // Insert into record file
            std::cout << "ready to insert into record file" << std::endl;
            // Insert into index
            for (size_t i = 0; i < tab_meta.indexes.size(); ++i)
            {
                auto &index = tab_meta.indexes[i];
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char *key = new char[index.col_tot_len];
                int offset = 0;
                for (size_t i = 0; i < index.col_num; ++i)
                {
                    memcpy(key + offset, insert_rec.data + index.cols[i].offset, index.cols[i].len);
                    offset += index.cols[i].len;
                }
                ih->insert_entry(key, rid, txn);
            }

            // 写日志
            InsertLogRecord *insert_log = new InsertLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), insert_rec, rid, tab_name);
            log_manager->add_log_to_buffer(insert_log);
            txn->set_prev_lsn(insert_log->lsn_);
            delete insert_log;
        }
        else if (rec->GetWriteType() == WType::UPDATE_TUPLE)
        {
            auto old_rec = rec->GetRecord();
            auto new_rec = sm_manager_->fhs_.at(tab_name).get()->get_record(rid, context.get());
            // 复原索引
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char old_key[index.col_tot_len];
                char new_key[index.col_tot_len];
                int old_offset = 0;
                int new_offset = 0;
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(old_key + old_offset, (&old_rec)->data + index.cols[i].offset, index.cols[i].len);
                    old_offset += index.cols[i].len;
                }
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(new_key + new_offset, new_rec->data + index.cols[i].offset, index.cols[i].len);
                    new_offset += index.cols[i].len;
                }
                if (memcmp(new_key, old_key, index.col_tot_len) != 0)
                {
                    if (!ih->unique_check(old_key, txn))
                        throw UniqueCheckError();
                }
            }
            for (auto &index : tab_meta.indexes)
            {
                auto ih = sm_manager_->ihs_.at(sm_manager_->get_ix_manager()->get_index_name(tab_name, index.cols)).get();
                char old_key[index.col_tot_len];
                char new_key[index.col_tot_len];
                int old_offset = 0, new_offset = 0;
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(old_key + old_offset, (&old_rec)->data + index.cols[i].offset, index.cols[i].len);
                    old_offset += index.cols[i].len;
                }
                for (int i = 0; i < index.col_num; ++i)
                {
                    memcpy(new_key + new_offset, new_rec->data + index.cols[i].offset, index.cols[i].len);
                    new_offset += index.cols[i].len;
                }
                if (memcmp(new_key, old_key, index.col_tot_len) != 0)
                {
                    ih->delete_entry(new_key, txn);
                    ih->insert_entry(old_key, rid, txn);
                }
            }

            // 复原记录
            sm_manager_->fhs_.at(tab_name).get()->update_record(rid, old_rec.data, context.get());
            // 写日志
            UpdateLogRecord *update_log = new UpdateLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), old_rec, *new_rec.get(), rid, tab_name);
            log_manager->add_log_to_buffer(update_log);
            txn->set_prev_lsn(update_log->lsn_);
            delete update_log;
        }

        w_recs->pop_back();
        delete rec;
    }

    // 2. 释放所有锁
    auto locks = txn->get_lock_set();
    for (auto &lock : *locks.get())
    {
        lock_manager_->unlock(txn, lock);
    }

    // 3. 清空事务相关资源，eg.锁集
    w_recs->clear();
    locks->clear();

    // 4. 把事务日志刷入磁盘中
    AbortLogRecord *abort_log = new AbortLogRecord(txn->get_transaction_id(), txn->get_prev_lsn());
    log_manager->add_log_to_buffer(abort_log);
    txn->set_prev_lsn(abort_log->lsn_);
    log_manager->flush_log_to_disk();
    delete abort_log;

    // 5. 更新事务状态
    // txn->set_state(TransactionState::ABORTED);
    // 如果需要支持MVCC请在上述过程中添加代码
}

void TransactionManager::GarbageCollection()
{
    for (auto txn_it = TransactionManager::txn_map.begin(); txn_it != TransactionManager::txn_map.end();)
    {
        auto txn = txn_it->second;

        // 跳过未提交的事务
        if (txn->get_state() != TransactionState::COMMITTED)
        {
            ++txn_it;
            continue;
        }
        if (txn->get_state() == TransactionState::COMMITTED)
        {
            delete txn;
        }

        txn_it = TransactionManager::txn_map.erase(txn_it);
    }
}