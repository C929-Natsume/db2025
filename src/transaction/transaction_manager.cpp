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

std::unordered_map<txn_id_t, Transaction *> TransactionManager::txn_map = {};

/**
 * @description: 事务的开始方法
 * @return {Transaction*} 开始事务的指针
 * @param {Transaction*} txn 事务指针，空指针代表需要创建新事务，否则开始已有事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
Transaction *TransactionManager::begin(Transaction *txn, LogManager *log_manager)
{
    std::cout << "开始新事务" << std::endl;
    // Todo:
    std::scoped_lock lock(latch_);
    // 1. 判断传入事务参数是否为空指针
    // 2. 如果为空指针，创建新事务
    if (txn == nullptr)
    {
        std::cout << "事务分发前next_txn_id为" << next_txn_id_ << std::endl;
        txn = new Transaction(next_txn_id_++);
        std::cout << "事务分发后next_txn_id为" << next_txn_id_ << std::endl;
    }
    // 3. 把开始事务加入到全局事务表中
    txn->set_start_ts(next_timestamp_++);

    txn->set_read_ts(last_commit_ts_.load());

    // 将事务添加到运行中的事务水印中
    running_txns_.AddTxn(txn->get_read_ts());

    txn_map.emplace(txn->get_transaction_id(), txn);

    // 日志记录开始事务
    BeginLogRecord *begin_log = new BeginLogRecord(txn->get_transaction_id());
    log_manager->add_log_to_buffer(begin_log);
    txn->set_prev_lsn(begin_log->lsn_);
    delete begin_log;

    std::cout << "新事务事务id为" << txn->get_transaction_id() << std::endl;
    std::cout << "事务开始时间戳为" << txn->get_start_ts() << std::endl;
    std::cout << "事务读时间戳为" << txn->get_read_ts() << std::endl;
    // 4. 返回当前事务指针
    return txn;
    // 如果需要支持MVCC请在上述过程中添加代码
}

/**
 * @description: 事务的提交方法
 * @param {Transaction*} txn 需要提交的事务
 * @param {LogManager*} log_manager 日志管理器指针
 */
void TransactionManager::commit(Transaction *txn, LogManager *log_manager)
{
    std::cout << "准备进行事务" << txn->get_transaction_id() << "的提交" << std::endl;
    // Todo:
    // std::scoped_lock lock(latch_);

    std::cout << "check" << std::endl;
    if (txn == nullptr)
        return;

    auto commit_ts = next_timestamp_++;
    txn->set_commit_ts(commit_ts);

    // 更新最后提交时间戳
    auto expected_last_commit_ts = last_commit_ts_.load();
    // 循环直到成功更新最后提交时间戳
    while (expected_last_commit_ts < commit_ts &&
           !last_commit_ts_.compare_exchange_weak(expected_last_commit_ts, commit_ts))
    {
    }

    // 更新水印中的提交时间戳并移除该事务
    running_txns_.UpdateCommitTs(commit_ts);
    running_txns_.RemoveTxn(txn->get_read_ts());

    std::cout << txn->GetUndoLogNum() << std::endl;
    // MVCC支持：遍历所有撤销日志，将时间戳设置为提交时间戳
    for (size_t i = 0; i < txn->GetUndoLogNum(); ++i)
    {
        auto undo_log = txn->GetUndoLog(i);
        undo_log.ts_ = commit_ts;
        txn->ModifyUndoLog(i, undo_log);
        std::cout << "更新撤销日志 " << i << " 的时间戳为提交时间戳: " << commit_ts << std::endl;
    }

    // 1. 如果存在未提交的写操作，提交所有的写操作
    auto w_recs = txn->get_write_set();
    for (auto it = w_recs->begin(); it != w_recs->end(); ++it)
    {
        auto rec = *it;
        auto rid = rec->GetRid();
        auto record_meta = sm_manager_->db_.get_tuple_meta(rid);
        // 更新记录的元数据时间戳为提交时间戳
        record_meta.ts_ = commit_ts;
        record_meta.is_inserting_ = false;
        sm_manager_->db_.SetTupleMeta(rid, record_meta);
        std::cout << "更新记录(" << rid.page_no << ", " << rid.slot_no
                  << ")的时间戳为提交时间戳: " << sm_manager_->db_.get_tuple_meta(rid).ts_ << std::endl;
    }

    while (w_recs->size() > 0)
    {
        auto rec = w_recs->back();
        w_recs->pop_back();
        delete rec;
    }

    std::cout << "准备释放锁" << std::endl;
    // 2. 释放所有锁
    auto locks = txn->get_lock_set();
    for (auto &lock : *locks.get())
    {
        if (lock.type_ == LockDataType::RECORD)
            std::cout << "该锁类型为RECORD,加在fd为" << lock.fd_ << "上第" << lock.rid_.page_no << "页第" << lock.rid_.slot_no << "个槽位的锁" << std::endl;
        if (lock.type_ == LockDataType::TABLE)
            std::cout << "该锁类型为TABLE,加在fd为" << lock.fd_ << "上的锁" << std::endl;
    }
    while (!locks->empty())
    {
        auto it = locks->begin();
        auto lock = *it;
        lock_manager_->unlock(txn, lock);
        std::cout << "释放锁成功" << std::endl;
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
    txn->set_state(TransactionState::COMMITTED);

    std::cout << "事务" << txn->get_transaction_id() << "已提交" << std::endl;

    return;
    // 如果需要支持MVCC请在上述过程中添加代码
}

/**
 * @description: 事务的终止（回滚）方法
 * @param {Transaction *} txn 需要回滚的事务
 * @param {LogManager} *log_manager 日志管理器指针
 */
void TransactionManager::abort(Transaction *txn, LogManager *log_manager)
{
    std::cout << "准备进行事务" << txn->get_transaction_id() << "的回滚" << std::endl;
    // Todo:
    // std::scoped_lock lock(latch_);
    if (txn == nullptr)
        return;

    // MVCC支持：从运行中的事务中移除
    running_txns_.RemoveTxn(txn->get_read_ts());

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
            // 恢复mvcc版本信息
            std::cout << "回滚INSERT操作，RID: (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;

            auto context = std::make_shared<Context>(lock_manager_, log_manager, txn);
            // 删除元数据
            sm_manager_->db_.tuple_metas.erase(rid);

            // 更新版本链接信息 - 删除插入操作的版本链接
            UpdateVersionLink(rid, std::nullopt);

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

            sm_manager_->fhs_.at(tab_name).get()->delete_record(rid, context.get());

            // 写日志
            DeleteLogRecord *delete_log = new DeleteLogRecord(txn->get_transaction_id(), txn->get_prev_lsn(), *del_rec.get(), rid, tab_name);
            log_manager->add_log_to_buffer(delete_log);
            txn->set_prev_lsn(delete_log->lsn_);
            delete delete_log;
        }
        else if (rec->GetWriteType() == WType::DELETE_TUPLE)
        {
            std::cout << "回滚DELETE操作，RID: (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;

            auto insert_rec = rec->GetRecord();

            // 恢复记录元数据
            TupleMeta record_meta;
            record_meta.ts_ = txn->get_read_ts(); // 恢复为事务开始时的时间戳
            record_meta.is_deleted_ = false;
            sm_manager_->db_.SetTupleMeta(rid, record_meta);
            // 恢复mvcc版本信息
            if (version_info_.find(rid.page_no) == version_info_.end())
            {
                std::cout << "发生错误，在回滚时找不到删除的版本信息！" << std::endl;
            }
            else
            {
                auto &page_info = version_info_[rid.page_no]->prev_version_;
                if (page_info.find(rid.slot_no) == page_info.end())
                {
                    std::cout << "发生错误，在回滚时找不到删除的槽位信息！" << std::endl;
                }
                else
                {
                    auto slot_version_undolink = page_info[rid.slot_no];
                    auto current_link = slot_version_undolink.prev_;
                    if (!current_link.IsValid())
                        std::cout << "恢复删除的版本信息时发生错误，当前链表为空！" << std::endl;
                    else
                    {
                        auto undo_log_optional = GetUndoLogOptional(current_link);
                        if (!undo_log_optional.has_value())
                            std::cout << "错误！回滚时找不到对应的删除撤销日志！" << std::endl;
                        else
                        {
                            auto undo_log = *undo_log_optional;
                            page_info[rid.slot_no] = VersionUndoLink(undo_log.prev_version_);
                            std::cout << "删除版本信息回滚成功" << std::endl;
                        }
                    }
                }
            }
            // 恢复记录
            // sm_manager_->fhs_.at(tab_name).get()->insert_record(rid, insert_rec.data);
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
            std::cout << "回滚UPDATE操作，RID: (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;
            // 恢复mvcc版本信息
            if (version_info_.find(rid.page_no) == version_info_.end())
            {
                std::cout << "发生错误，在回滚时找不到更改前的版本信息！" << std::endl;
            }
            else
            {
                auto &page_info = version_info_[rid.page_no]->prev_version_;
                if (page_info.find(rid.slot_no) == page_info.end())
                {
                    std::cout << "发生错误，在回滚时找不到更改前的槽位信息！" << std::endl;
                }
                else
                {
                    auto slot_version_undolink = page_info[rid.slot_no];
                    auto current_link = slot_version_undolink.prev_;
                    if (!current_link.IsValid())
                        std::cout << "恢复更新版本信息时发生错误，当前链表为空！" << std::endl;
                    else
                    {
                        auto undo_log_optional = GetUndoLogOptional(current_link);
                        if (!undo_log_optional.has_value())
                            std::cout << "错误！回滚时找不到对应的更新撤销日志！" << std::endl;
                        else
                        {
                            auto undo_log = *undo_log_optional;
                            page_info[rid.slot_no] = VersionUndoLink(undo_log.prev_version_);
                            std::cout << "更新版本信息回滚成功" << std::endl;
                        }
                    }
                }
            }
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

            // 更新记录元数据
            auto record_meta = sm_manager_->db_.get_tuple_meta(rid);
            record_meta.ts_ = txn->get_read_ts(); // 恢复为事务开始时的时间戳
            sm_manager_->db_.SetTupleMeta(rid, record_meta);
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
        if (lock.type_ == LockDataType::RECORD)
            std::cout << "该锁类型为RECORD,加在fd为" << lock.fd_ << "上第" << lock.rid_.page_no << "页第" << lock.rid_.slot_no << "个槽位的锁" << std::endl;
        if (lock.type_ == LockDataType::TABLE)
            std::cout << "该锁类型为TABLE,加在fd为" << lock.fd_ << "上的锁" << std::endl;
    }
    while (!locks->empty())
    {
        auto it = locks->begin();
        auto lock = *it;
        lock_manager_->unlock(txn, lock);
        std::cout << "释放锁成功" << std::endl;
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
    txn->set_state(TransactionState::ABORTED);

    // 如果需要支持MVCC请在上述过程中添加代码
}

timestamp_t TransactionManager::GetWatermark()
{
    return running_txns_.GetWatermark();
}

bool TransactionManager::UpdateUndoLink(Rid rid, std::optional<UndoLink> prev_link,
                                        std::function<bool(std::optional<UndoLink>)> &&check)
{
    // 获取页面版本信息
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    if (version_info_.find(rid.page_no) == version_info_.end())
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
    auto page_version_info = version_info_[rid.page_no];

    version_lock.unlock();

    // 更新特定槽位的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);

    // 如果提供了检查函数，则先检查
    if (check)
    {
        std::optional<UndoLink> current_link;
        auto it = page_version_info->prev_version_.find(rid.slot_no);
        if (it != page_version_info->prev_version_.end())
            current_link = it->second.prev_;

        if (!check(current_link))
            return false;
    }

    // 更新链接
    if (prev_link.has_value())
        page_version_info->prev_version_[rid.slot_no] = VersionUndoLink{*prev_link};
    else
        page_version_info->prev_version_.erase(rid.slot_no);

    return true;
}

/**
 * @brief 更新一个版本链接
 */
bool TransactionManager::UpdateVersionLink(Rid rid, std::optional<VersionUndoLink> prev_version,
                                           std::function<bool(std::optional<VersionUndoLink>)> &&check)
{
    // 获取页面版本信息
    std::cout << "开始为第" << rid.page_no << "页第" << rid.slot_no << "槽位更新版本信息" << std::endl;
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
    if (version_info_.find(rid.page_no) == version_info_.end())
    {
        std::cout << "创建第" << rid.page_no << "页的版本信息" << std::endl;
        version_info_[rid.page_no] = std::make_shared<PageVersionInfo>();
    }
    auto page_version_info = version_info_[rid.page_no];

    version_lock.unlock();

    // 更新特定槽位的版本链接
    std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);

    // 如果提供了检查函数，则先检查
    if (check)
    {
        std::optional<VersionUndoLink> current_link;
        auto it = page_version_info->prev_version_.find(rid.slot_no);
        if (it != page_version_info->prev_version_.end())
            current_link = it->second;

        if (!check(current_link))
            return false;
    }

    // 更新链接
    if (prev_version.has_value())
    {
        std::cout << "上个版本存在值，更新版本链" << std::endl;
        std::cout << "为第" << rid.page_no << "页第" << rid.slot_no << "槽位更新版本信息" << std::endl;
        page_version_info->prev_version_[rid.slot_no] = *prev_version;
    }
    else
    {
        std::cout << "上个版本不存在值，删除版本链" << std::endl;
        page_version_info->prev_version_.erase(rid.slot_no);
    }

    return true;
}

/**
 * @brief 获取表堆元组的第一个撤销日志链接
 */
std::optional<UndoLink> TransactionManager::GetUndoLink(Rid rid)
{
    // 获取页面版本信息
    std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);
    auto version_info_it = version_info_.find(rid.page_no);
    if (version_info_it == version_info_.end())
        return std::nullopt;

    auto page_version_info = version_info_it->second;
    version_lock.unlock();

    // 获取特定槽位的版本链接
    std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    auto it = page_version_info->prev_version_.find(rid.slot_no);
    if (it == page_version_info->prev_version_.end())
        return std::nullopt;

    return it->second.prev_;
}

/**
 * @brief 获取表堆元组的第一个版本链接
 */
std::optional<VersionUndoLink> TransactionManager::GetVersionLink(Rid rid)
{
    // 获取页面版本信息
    std::cout << "开始寻找第" << rid.page_no << "页" << "第" << rid.slot_no << "槽位的版本信息" << std::endl;
    std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);
    auto version_info_it = version_info_.find(rid.page_no);
    if (version_info_it == version_info_.end())
    {
        std::cout << "未找到该页的版本信息" << std::endl;
        return std::nullopt;
    }

    auto page_version_info = version_info_it->second;
    version_lock.unlock();

    // 获取特定槽位的版本链接
    std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
    auto it = page_version_info->prev_version_.find(rid.slot_no);
    if (it == page_version_info->prev_version_.end())
    {
        std::cout << "未找到该槽位的版本信息" << std::endl;
        return std::nullopt;
    }
    std::cout << "旧版本链接获取成功" << std::endl;
    return it->second;
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志。如果事务不存在，返回 nullopt。
 */
std::optional<UndoLog> TransactionManager::GetUndoLogOptional(UndoLink link)
{
    if (link.prev_txn_ == INVALID_TXN_ID)
        return std::nullopt;

    // 获取事务
    std::unique_lock<std::mutex> lock(latch_);
    auto txn_it = txn_map.find(link.prev_txn_);
    if (txn_it == txn_map.end())
        return std::nullopt;
    lock.unlock();

    // 获取撤销日志
    auto txn = txn_it->second;
    if (link.prev_log_idx_ >= static_cast<int>(txn->GetUndoLogNum()))
        throw LogIndexOutOfBoundError();

    return txn->GetUndoLog(link.prev_log_idx_);
}

/**
 * @brief 访问事务撤销日志缓冲区并获取撤销日志
 */
UndoLog TransactionManager::GetUndoLog(UndoLink link)
{
    if (link.prev_txn_ == INVALID_TXN_ID)
        throw UndoLinkNotFoundError();

    // 获取事务
    std::unique_lock<std::mutex> lock(latch_);
    auto txn_it = txn_map.find(link.prev_txn_);
    if (txn_it == txn_map.end())
        throw UndoLinkNotFoundError();
    lock.unlock();

    // 获取撤销日志
    auto txn = txn_it->second;
    if (link.prev_log_idx_ >= static_cast<int>(txn->GetUndoLogNum()))
        throw LogIndexOutOfBoundError();

    return txn->GetUndoLog(link.prev_log_idx_);
}

// /**
//  * @brief 垃圾回收。仅在所有事务都未访问时调用
//  */
// void TransactionManager::GarbageCollection(LogManager *log_manager)
// {
//     std::cout << "开始垃圾回收" << std::endl;

//     // 获取当前最低读时间戳（水印）
//     timestamp_t watermark = GetWatermark();
//     std::cout << "当前水印为" << watermark << std::endl;

//     // 通过dbmeta中的tuple_metas遍历所有记录
//     // 注意：这里我们直接遍历数据库中所有记录的元数据
//     for (const auto& tuple_meta_entry : sm_manager_->db_.tuple_metas) {
//         Rid rid = tuple_meta_entry.first;

//         // 通过RID获取tuple的VersionLink
//         auto version_link = GetVersionLink(rid);
//         if (!version_link.has_value()) {
//             // 没有版本链接，跳过
//             continue;
//         }

//         // 遍历tuple的undo log链
//         auto current_link = version_link->prev_;
//         while (current_link.IsValid()) {
//             // 获取版本对应的撤销日志
//             auto undo_log_optional = GetUndoLogOptional(current_link);

//             // 如果找不到撤销日志或者产生了悬空指针，跳出循环
//             if (!undo_log_optional.has_value()) {
//                 break;
//             }

//             auto undo_log = *undo_log_optional;

//             // 如果undo log ts < watermark, 将undo log的is_delete置为true
//             if (undo_log.ts_ < watermark)
//             {
//                 undo_log.is_deleted_ = true;
//                 // 更新撤销日志
//                 std::unique_lock<std::mutex> lock(latch_);
//                 auto txn_it = txn_map.find(current_link.prev_txn_);
//                 if (txn_it != txn_map.end())
//                 {
//                     auto txn = txn_it->second;
//                     txn->ModifyUndoLog(current_link.prev_log_idx_, undo_log);
//                 }
//                 lock.unlock();
//             }

//             // 移动到下一个版本
//             current_link = undo_log.prev_version_;
//         }
//     }

//     // 遍历所有txn，如果txn的所有undo log被删除，则将txn从txn_map_中移除
//     // 但是不能删除未提交(COMMITTED)的txn
//     std::unique_lock<std::mutex> lock(latch_);
//     for (auto txn_it = txn_map.begin(); txn_it != txn_map.end();) {
//         auto txn = txn_it->second;

//         // 跳过未提交的事务
//         if (txn->get_state() != TransactionState::COMMITTED) {
//             ++txn_it;
//             continue;
//         }

//         // 检查该事务的所有undo log是否都被标记为删除
//         bool all_deleted = true;
//         auto undo_logs = txn->get_undo_log();
//         for (const auto& undo_log : undo_logs) {
//             if (!undo_log.is_deleted_) {
//                 all_deleted = false;
//                 break;
//             }
//         }

//         // 如果所有undo log都被删除，则移除该事务
//         if (all_deleted)
//         {
//             std::cout<<"事务"<<txn->get_transaction_id()<<"被从事务表中清除"<<std::endl;
//             txn_it = txn_map.erase(txn_it);
//         }
//         else
//             ++txn_it;
//     }
//     lock.unlock();

//     std::cout << "垃圾回收完成" << std::endl;
// }

/**
 * @brief 垃圾回收。仅在所有事务都未访问时调用
 */
void TransactionManager::GarbageCollection(LogManager *log_manager)
{
    std::cout << "开始垃圾回收" << std::endl;

    // 获取当前最低读时间戳（水印）
    timestamp_t watermark = GetWatermark();
    std::cout << "当前水印为" << watermark << std::endl;

    // 通过dbmeta中的tuple_metas遍历所有记录
    // 注意：这里我们直接遍历数据库中所有记录的元数据
    auto &tuple_metas = sm_manager_->db_.tuple_metas;
    for (auto tuple_meta_it = tuple_metas.begin(); tuple_meta_it != tuple_metas.end();)
    {
        Rid rid = tuple_meta_it->first;
        TupleMeta tuple_meta = tuple_meta_it->second;

        // 如果元组被逻辑删除，可以删除其物理元组
        if (tuple_meta.is_deleted_)
        {
            std::cout << "发现被逻辑删除的元组 (" << rid.page_no << ", " << rid.slot_no << ")，准备删除物理元组" << std::endl;

            // 查找该元组属于哪个表
            bool found_table = false;
            for (const auto &table_pair : sm_manager_->fhs_)
            {
                const std::string &table_name = table_pair.first;
                RmFileHandle *file_handle = table_pair.second.get();

                // 检查该表是否包含这个RID
                if (rid.page_no < file_handle->get_file_size() && file_handle->is_record(rid))
                {
                    // 创建上下文用于删除记录
                    auto context = std::make_shared<Context>(lock_manager_, log_manager, nullptr);

                    // 删除物理记录
                    file_handle->delete_record(rid, context.get());
                    std::cout << "已删除表 " << table_name << " 中的物理元组 (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;

                    // 也需要删除版本信息
                    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);
                    auto page_it = version_info_.find(rid.page_no);
                    if (page_it != version_info_.end())
                    {
                        auto page_version_info = page_it->second;
                        version_lock.unlock();

                        std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
                        page_version_info->prev_version_.erase(rid.slot_no);
                        std::cout << "已删除版本信息 (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;
                    }

                    found_table = true;
                    break;
                }
            }

            // 如果找到了对应的表并删除了物理元组，则从元数据中也删除该条目
            if (found_table)
            {
                tuple_meta_it = tuple_metas.erase(tuple_meta_it);
                continue; // 继续下一个元组
            }
        }

        // 通过RID获取tuple的VersionLink
        auto version_link = GetVersionLink(rid);
        if (!version_link.has_value())
        {
            // 没有版本链接，跳过
            ++tuple_meta_it;
            continue;
        }

        // 遍历tuple的undo log链
        auto current_link = version_link->prev_;
        while (current_link.IsValid())
        {
            // 获取版本对应的撤销日志
            auto undo_log_optional = GetUndoLogOptional(current_link);

            // 如果找不到撤销日志或者产生了悬空指针，跳出循环
            if (!undo_log_optional.has_value())
            {
                break;
            }

            auto undo_log = *undo_log_optional;

            // 如果undo log ts < watermark, 将undo log的is_delete置为true
            if (undo_log.ts_ < watermark)
            {
                undo_log.is_deleted_ = true;
                // 更新撤销日志
                std::unique_lock<std::mutex> lock(latch_);
                auto txn_it = txn_map.find(current_link.prev_txn_);
                if (txn_it != txn_map.end())
                {
                    auto txn = txn_it->second;
                    txn->ModifyUndoLog(current_link.prev_log_idx_, undo_log);
                }
                lock.unlock();
            }

            // 移动到下一个版本
            current_link = undo_log.prev_version_;
        }

        ++tuple_meta_it;
    }

    // 遍历所有txn，如果txn的所有undo log被删除，则将txn从txn_map_中移除
    // 但是不能删除未提交(COMMITTED)的txn
    std::unique_lock<std::mutex> lock(latch_);
    for (auto txn_it = txn_map.begin(); txn_it != txn_map.end();)
    {
        auto txn = txn_it->second;

        // 跳过未提交的事务
        if (txn->get_state() != TransactionState::COMMITTED)
        {
            ++txn_it;
            continue;
        }

        // 检查该事务的所有undo log是否都被标记为删除
        bool all_deleted = true;
        auto undo_logs = txn->get_undo_log();
        for (const auto &undo_log : undo_logs)
        {
            if (!undo_log.is_deleted_)
            {
                all_deleted = false;
                break;
            }
        }

        // 如果所有undo log都被删除，则移除该事务
        if (all_deleted)
        {
            txn_it = txn_map.erase(txn_it);
        }
        else
        {
            ++txn_it;
        }
    }
    lock.unlock();

    std::cout << "垃圾回收完成" << std::endl;
}

/**
 * @brief 将版本信息序列化到磁盘
 */
void TransactionManager::SerializeVersionInfo(const std::string &db_path)
{
    std::string version_file = db_path + "/version_info.dat";
    std::ofstream outfile(version_file, std::ios::binary);

    if (!outfile.is_open())
    {
        std::cerr << "无法打开版本信息文件进行写入: " << version_file << std::endl;
        return;
    }

    // 获取共享锁以安全地读取version_info_
    std::shared_lock<std::shared_mutex> version_lock(version_info_mutex_);

    // 写入版本信息的数量
    size_t page_count = version_info_.size();
    outfile.write(reinterpret_cast<const char *>(&page_count), sizeof(page_count));

    // 遍历每个页面的版本信息
    for (const auto &page_entry : version_info_)
    {
        page_id_t page_id = page_entry.first;
        const auto &page_version_info = page_entry.second;

        // 写入页面ID
        outfile.write(reinterpret_cast<const char *>(&page_id), sizeof(page_id));

        // 获取页面版本信息的锁
        std::shared_lock<std::shared_mutex> page_lock(page_version_info->mutex_);

        // 写入该页面的槽位数量
        size_t slot_count = page_version_info->prev_version_.size();
        std::cout << "正在写入版本信息 (" << page_id << ")" << std::endl;
        std::cout << "该页slot数量为:" << page_version_info->prev_version_.size() << std::endl;
        outfile.write(reinterpret_cast<const char *>(&slot_count), sizeof(slot_count));

        // 遍历每个槽位的版本信息
        for (const auto &slot_entry : page_version_info->prev_version_)
        {
            Rid rid;
            rid.page_no = page_id;
            rid.slot_no = slot_entry.first;
            std::cout << "正在写入版本信息 (" << rid.page_no << ", " << rid.slot_no << ")" << std::endl;

            const VersionUndoLink &version_link = slot_entry.second;

            // 写入RID
            outfile.write(reinterpret_cast<const char *>(&rid.page_no), sizeof(rid.page_no));
            outfile.write(reinterpret_cast<const char *>(&rid.slot_no), sizeof(rid.slot_no));

            // 写入VersionUndoLink信息
            bool has_prev = (version_link.prev_.prev_txn_ != INVALID_TXN_ID);
            std::cout << "是否有prev:" << has_prev << std::endl;
            outfile.write(reinterpret_cast<const char *>(&has_prev), sizeof(has_prev));

            if (has_prev)
            {
                // 写入UndoLink信息
                outfile.write(reinterpret_cast<const char *>(&version_link.prev_.prev_txn_), sizeof(version_link.prev_.prev_txn_));
                outfile.write(reinterpret_cast<const char *>(&version_link.prev_.prev_log_idx_), sizeof(version_link.prev_.prev_log_idx_));
            }

            // 写入in_progress_标志
            outfile.write(reinterpret_cast<const char *>(&version_link.in_progress_), sizeof(version_link.in_progress_));
        }
    }

    outfile.close();
    std::cout << "版本信息已序列化到: " << version_file << std::endl;
}
/**
 * @brief 从磁盘反序列化版本信息
 */
void TransactionManager::DeserializeVersionInfo(const std::string &db_path)
{
    std::string version_file = db_path + "/version_info.dat";
    std::ifstream infile(version_file, std::ios::binary);

    if (!infile.is_open())
    {
        std::cout << "版本信息文件不存在，跳过加载: " << version_file << std::endl;
        return;
    }

    // 获取独占锁以安全地写入version_info_
    std::unique_lock<std::shared_mutex> version_lock(version_info_mutex_);

    // 读取版本信息的数量
    size_t page_count;
    infile.read(reinterpret_cast<char *>(&page_count), sizeof(page_count));

    // 读取每个页面的版本信息
    for (size_t i = 0; i < page_count; i++)
    {
        page_id_t page_id;
        infile.read(reinterpret_cast<char *>(&page_id), sizeof(page_id));

        // 创建页面版本信息
        if (version_info_.find(page_id) == version_info_.end())
        {
            std::cout << "创建页面版本信息: " << page_id << std::endl;
            version_info_[page_id] = std::make_shared<PageVersionInfo>();
        }
        auto page_version_info = version_info_[page_id];

        // 获取页面版本信息的锁
        std::unique_lock<std::shared_mutex> page_lock(page_version_info->mutex_);
        version_lock.unlock(); // 释放外层锁

        // 读取该页面的槽位数量
        size_t slot_count;
        infile.read(reinterpret_cast<char *>(&slot_count), sizeof(slot_count));
        std::cout << "读取槽位数量: " << slot_count << std::endl;
        // 读取每个槽位的版本信息
        for (size_t j = 0; j < slot_count; j++)
        {
            Rid rid;
            infile.read(reinterpret_cast<char *>(&rid.page_no), sizeof(rid.page_no));
            infile.read(reinterpret_cast<char *>(&rid.slot_no), sizeof(rid.slot_no));

            VersionUndoLink version_link;

            // 读取UndoLink信息
            bool has_prev;
            infile.read(reinterpret_cast<char *>(&has_prev), sizeof(has_prev));

            if (has_prev)
            {
                std::cout << "读取UndoLink信息: " << rid.page_no << " " << rid.slot_no << std::endl;
                infile.read(reinterpret_cast<char *>(&version_link.prev_.prev_txn_), sizeof(version_link.prev_.prev_txn_));
                infile.read(reinterpret_cast<char *>(&version_link.prev_.prev_log_idx_), sizeof(version_link.prev_.prev_log_idx_));
            }
            else
            {
                std::cout << "该版本之前不存在信息" << rid.page_no << " " << rid.slot_no << std::endl;
                // 如果没有前一个链接，确保初始化为无效值
                version_link.prev_.prev_txn_ = INVALID_TXN_ID;
                version_link.prev_.prev_log_idx_ = -1;
            }

            // 读取in_progress_标志
            infile.read(reinterpret_cast<char *>(&version_link.in_progress_), sizeof(version_link.in_progress_));

            // 存储版本信息
            page_version_info->prev_version_[rid.slot_no] = version_link;
        }

        page_lock.unlock();  // 显式释放内层锁
        version_lock.lock(); // 重新获取外层锁
    }

    infile.close();
    std::cout << "版本信息已从磁盘加载" << std::endl;
}

void TransactionManager::close_db()
{
    // 序列化版本信息到磁盘
    char *cwd = getcwd(NULL, 0);
    if (cwd != NULL)
    {
        std::string db_path(cwd);
        free(cwd);
        SerializeTransactionState(db_path);
    }

    // 调用SmManager的关闭数据库方法
    if (sm_manager_ != nullptr)
    {
        sm_manager_->close_db();
    }
}

void TransactionManager::open_db(const std::string &db_name)
{
    // 调用SmManager的打开数据库方法
    if (sm_manager_ != nullptr)
    {
        sm_manager_->open_db(db_name);
        std::cout << "finish open_db" << std::endl;

        // 获取当前工作目录
        char *cwd = getcwd(NULL, 0);
        if (cwd != NULL)
        {
            std::string db_path(cwd);
            free(cwd);
            DeserializeTransactionState(db_path);
        }
    }
}

/**
 * @brief 将事务管理器状态序列化到磁盘
 */
void TransactionManager::SerializeTransactionState(const std::string &db_path)
{
    std::string state_file = db_path + "/transaction_state.dat";
    std::ofstream outfile(state_file, std::ios::binary);

    if (!outfile.is_open())
    {
        std::cerr << "无法打开事务状态文件进行写入: " << state_file << std::endl;
        return;
    }

    // 写入关键状态信息
    outfile.write(reinterpret_cast<const char *>(&next_txn_id_), sizeof(next_txn_id_));
    outfile.write(reinterpret_cast<const char *>(&next_timestamp_), sizeof(next_timestamp_));
    auto last_commit_ts = last_commit_ts_.load();
    outfile.write(reinterpret_cast<const char *>(&last_commit_ts), sizeof(last_commit_ts));

    std::cout << "序列化关键状态信息: " << next_txn_id_ << " " << next_timestamp_ << " " << last_commit_ts << std::endl;
    outfile.close();
    std::cout << "事务管理器状态已序列化到: " << state_file << std::endl;
}

/**
 * @brief 从磁盘反序列化事务管理器状态
 */
void TransactionManager::DeserializeTransactionState(const std::string &db_path)
{
    std::string state_file = db_path + "/transaction_state.dat";
    std::ifstream infile(state_file, std::ios::binary);

    if (!infile.is_open())
    {
        std::cout << "事务状态文件不存在，使用默认值: " << state_file << std::endl;
        return;
    }

    // 读取关键状态信息
    txn_id_t saved_txn_id;
    timestamp_t saved_timestamp;
    timestamp_t saved_last_commit_ts;

    infile.read(reinterpret_cast<char *>(&saved_txn_id), sizeof(saved_txn_id));
    infile.read(reinterpret_cast<char *>(&saved_timestamp), sizeof(saved_timestamp));
    infile.read(reinterpret_cast<char *>(&saved_last_commit_ts), sizeof(saved_last_commit_ts));

    infile.close();

    // 恢复状态信息
    next_txn_id_ = saved_txn_id;
    next_timestamp_ = saved_timestamp;
    last_commit_ts_.store(saved_last_commit_ts);

    std::cout << "事务管理器状态已从磁盘加载" << std::endl;
    std::cout << "恢复的事务ID: " << next_txn_id_ << std::endl;
    std::cout << "恢复的时间戳: " << next_timestamp_ << std::endl;
    std::cout << "恢复的最后提交时间戳: " << last_commit_ts_.load() << std::endl;
}

void TransactionManager::checkpoint(Context *context, SmManager *sm_manager)
{
    std::scoped_lock lock(latch_);
    std::cout << "start checkpoint" << std::endl;
    this->commit(context->txn_, context->log_mgr_);
    std::cout << "finish commit current txn" << std::endl;
    // 等待现有事务完成
    std::mutex mtx;
    std::unique_lock<std::mutex> lck(mtx);
    cv_.wait(lck, [&]()
             { return std::all_of(txn_map.begin(), txn_map.end(), [&](const auto &pair)
                                  { return pair.second->get_state() == TransactionState::COMMITTED || pair.second->get_state() == TransactionState::ABORTED; }); });
    std::cout << "all txn finished" << std::endl;
    // 刷新磁盘
    next_timestamp_++;
    last_commit_ts_++;
    char *cwd = getcwd(NULL, 0);
    if (cwd != NULL)
    {
        std::string db_path(cwd);
        free(cwd);
        SerializeTransactionState(db_path);
    }

    sm_manager->flush_meta();
    sm_manager->flush_all_pages();

    std::cout << "finish flush all pages" << std::endl;
    // 添加日志
    next_timestamp_--;
    last_commit_ts_--;
    CheckpointLogRecord log_record;
    context->log_mgr_->add_checkpoint_log(&log_record);
}
