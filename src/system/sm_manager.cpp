/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "sm_manager.h"

#include <sys/stat.h>
#include <unistd.h>

#include <fstream>

#include "index/ix.h"
#include "record/rm.h"
#include "record_printer.h"

/**
 * @description: 判断是否为一个文件夹
 * @return {bool} 返回是否为一个文件夹
 * @param {string&} db_name 数据库文件名称，与文件夹同名
 */
bool SmManager::is_dir(const std::string &db_name)
{
    struct stat st;
    return stat(db_name.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

/**
 * @description: 创建数据库，所有的数据库相关文件都放在数据库同名文件夹下
 * @param {string&} db_name 数据库名称
 */
void SmManager::create_db(const std::string &db_name)
{
    if (is_dir(db_name))
    {
        throw DatabaseExistsError(db_name);
    }
    // 为数据库创建一个子目录
    std::string cmd = "mkdir " + db_name;
    if (system(cmd.c_str()) < 0)
    { // 创建一个名为db_name的目录
        throw UnixError();
    }
    if (chdir(db_name.c_str()) < 0)
    { // 进入名为db_name的目录
        throw UnixError();
    }
    // 创建系统目录
    DbMeta *new_db = new DbMeta();
    new_db->name_ = db_name;

    // 注意，此处ofstream会在当前目录创建(如果没有此文件先创建)和打开一个名为DB_META_NAME的文件
    std::ofstream ofs(DB_META_NAME);

    // 将new_db中的信息，按照定义好的operator<<操作符，写入到ofs打开的DB_META_NAME文件中
    ofs << *new_db; // 注意：此处重载了操作符<<

    delete new_db;

    // 创建日志文件
    disk_manager_->create_file(LOG_FILE_NAME);
    disk_manager_->create_file(CHECKPOINT_FILE_NAME);

    // 回到根目录
    if (chdir("..") < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 删除数据库，同时需要清空相关文件以及数据库同名文件夹
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::drop_db(const std::string &db_name)
{
    if (!is_dir(db_name))
    {
        throw DatabaseNotFoundError(db_name);
    }
    std::string cmd = "rm -r " + db_name;
    if (system(cmd.c_str()) < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 打开数据库，找到数据库对应的文件夹，并加载数据库元数据和相关文件
 * @param {string&} db_name 数据库名称，与文件夹同名
 */
void SmManager::open_db(const std::string &db_name)
{
    if (!is_dir(db_name))
    {
        throw DatabaseNotFoundError(db_name);
    }
    // 进入数据库目录
    if (chdir(db_name.c_str()) < 0)
    {
        throw UnixError();
    }
    std::cout << "Open database: " << db_name << std::endl;
    // 读取元数据
    std::ifstream ifs(DB_META_NAME);
    if (!ifs.is_open())
    {
        throw FileNotFoundError(DB_META_NAME);
    }
    std::cout << "step1" << std::endl;
    ifs >> db_;
    std::cout << "step2" << std::endl;
    ifs.close();
    std::cout << "step3" << std::endl;
    // 打开所有的表文件
    for (auto &entry : db_.tabs_)
    {
        fhs_.emplace(entry.first, rm_manager_->open_file(entry.first));
    }
    std::cout << "step4" << std::endl;
    // 打开所有的索引文件
    for (auto &entry : db_.tabs_)
    {
        auto &tab = entry.second;
        for (auto &index : tab.indexes)
        {
            std::vector<std::string> col_names;
            for (auto &col : index.cols)
            {
                col_names.push_back(col.name);
            }
            ihs_.emplace(tab.name, ix_manager_->open_index(tab.name, col_names));
        }
    }
    std::cout << "step5" << std::endl;
}

/**
 * @description: 把数据库相关的元数据刷入磁盘中
 */
void SmManager::flush_meta()
{
    // 默认清空文件
    std::ofstream ofs(DB_META_NAME);
    ofs << db_;
    std::cout << "Flush database metadata to disk." << std::endl;
}

/**
 * @description: 关闭数据库并把数据落盘
 */
void SmManager::close_db()
{

    // 设置数据库为关闭状态
    db_.set_close(true);

    // 刷新元数据到磁盘
    flush_meta();
    // 关闭所有的表文件
    for (auto &entry : fhs_)
    {
        rm_manager_->close_file(entry.second.get());
    }
    fhs_.clear();

    // 关闭所有的索引文件
    for (auto &entry : ihs_)
    {
        ix_manager_->close_index(entry.second.get());
    }
    ihs_.clear();

    // 回到根目录
    if (chdir("..") < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 显示所有的表,通过测试需要将其结果写入到output.txt,详情看题目文档
 * @param {Context*} context
 */
void SmManager::show_tables(Context *context)
{
    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    outfile << "| Tables |\n";
    RecordPrinter printer(1);
    printer.print_separator(context);
    printer.print_record({"Tables"}, context);
    printer.print_separator(context);
    for (auto &entry : db_.tabs_)
    {
        auto &tab = entry.second;
        printer.print_record({tab.name}, context);
        outfile << "| " << tab.name << " |\n";
    }
    printer.print_separator(context);
    outfile.close();
}

/**
 * @description: 显示表的元数据
 * @param {string&} tab_name 表名称
 * @param {Context*} context
 */
void SmManager::desc_table(const std::string &tab_name, Context *context)
{
    TabMeta &tab = db_.get_table(tab_name);

    std::vector<std::string> captions = {"Field", "Type", "Index"};
    RecordPrinter printer(captions.size());
    // Print header
    printer.print_separator(context);
    printer.print_record(captions, context);
    printer.print_separator(context);
    // Print fields
    for (auto &col : tab.cols)
    {
        std::vector<std::string> field_info = {col.name, coltype2str(col.type), col.index ? "YES" : "NO"};
        printer.print_record(field_info, context);
    }
    // Print footer
    printer.print_separator(context);
}

/**
 * @description: 创建表
 * @param {string&} tab_name 表的名称
 * @param {vector<ColDef>&} col_defs 表的字段
 * @param {Context*} context
 */
void SmManager::create_table(const std::string &tab_name, const std::vector<ColDef> &col_defs, Context *context)
{
    if (db_.is_table(tab_name))
    {
        throw TableExistsError(tab_name);
    }
    // Create table meta
    int curr_offset = 0;
    TabMeta tab;
    tab.name = tab_name;
    for (auto &col_def : col_defs)
    {
        ColMeta col = {.tab_name = tab_name,
                       .name = col_def.name,
                       .type = col_def.type,
                       .len = col_def.len,
                       .offset = curr_offset,
                       .index = false};
        curr_offset += col_def.len;
        tab.cols.push_back(col);
    }
    // Create & open record file
    int record_size = curr_offset; // record_size就是col meta所占的大小（表的元数据也是以记录的形式进行存储的）
    rm_manager_->create_file(tab_name, record_size);
    db_.tabs_[tab_name] = tab;
    // fhs_[tab_name] = rm_manager_->open_file(tab_name);
    fhs_.emplace(tab_name, rm_manager_->open_file(tab_name));

    flush_meta();
}

/**
 * @description: 删除表
 * @param {string&} tab_name 表的名称
 * @param {Context*} context
 */
void SmManager::drop_table(const std::string &tab_name, Context *context)
{
    if (!db_.is_table(tab_name))
    {
        throw TableNotFoundError(tab_name);
    }

    // 删除记录文件
    if (fhs_.find(tab_name) != fhs_.end())
    {
        auto rh = fhs_[tab_name].get();
        for (int i = 0; i < rh->get_file_size(); i++)
            buffer_pool_manager_->delete_page(PageId{rh->GetFd(), i});
        rm_manager_->close_file(fhs_[tab_name].get());
        rm_manager_->destroy_file(tab_name);
        fhs_.erase(tab_name);
    }

    // 删除索引文件
    if (ihs_.find(tab_name) != ihs_.end())
    {
        ix_manager_->close_index(ihs_[tab_name].get());
        ix_manager_->destroy_index(tab_name, db_.tabs_[tab_name].cols);
        ihs_.erase(tab_name);
    }

    // 删除元数据
    db_.tabs_[tab_name].indexes.clear();
    db_.tabs_[tab_name].cols.clear();
    db_.tabs_.erase(tab_name);

    flush_meta();
}

/**
 * @description: 创建索引
 * @param {string&} tab_name 表的名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::create_index(const std::string &tab_name, const std::vector<std::string> &col_names, Context *context)
{
    if (!db_.is_table(tab_name))
        throw TableNotFoundError(tab_name);

    TabMeta &tab = db_.get_table(tab_name);

    // 检查字段是否存在并获取其元数据
    std::vector<ColMeta> cols;
    size_t col_tot_len = 0;
    for (const auto &col_name : col_names)
    {
        bool found = false;
        for (const auto &col : tab.cols)
        {
            if (col.name == col_name)
            {
                cols.push_back(col);
                col_tot_len += col.len;
                found = true;
                break;
            }
        }
        if (!found)
        {
            throw ColumnNotFoundError(col_name);
        }
    }

    // 检查是否已有相同的索引存在
    if (ix_manager_->exists(tab_name, col_names))
        throw IndexExistsError(tab_name, col_names);

    // 创建索引文件
    ix_manager_->create_index(tab_name, cols);

    // 更新 TabMeta 中的索引信息
    IndexMeta index_meta;
    index_meta.tab_name = tab_name; // 索引名可选，此处为空
    index_meta.cols = cols;
    index_meta.col_num = cols.size();
    index_meta.col_tot_len = col_tot_len;

    // 打开索引文件（准备后续插入数据）
    auto ih = ix_manager_->open_index(tab_name, cols);
    auto ix_name = ix_manager_->get_index_name(tab_name, cols);

    // 获取记录文件句柄
    RmFileHandle *rfh = fhs_.at(tab_name).get();
    // 创建扫描器并遍历所有记录
    for (RmScan rm_scan(rfh); !rm_scan.is_end(); rm_scan.next())
    {
        auto rec = rfh->get_record(rm_scan.rid(), context);
        char *key = new char[col_tot_len];
        int offset = 0;
        for (size_t i = 0; i < cols.size(); ++i)
        {
            auto col_offset = tab.get_col(cols[i].name)->offset;
            memcpy(key + offset, rec->data + col_offset, cols[i].len);
            offset += cols[i].len;
        }
        // 插入索引项
        ih->insert_entry(key, rm_scan.rid(), nullptr);
        std::cout << "insert index item successfully" << std::endl;
    }

    ihs_.emplace(ix_name, std::move(ih));
    tab.indexes.push_back(index_meta);

    // 刷新元数据到磁盘
    flush_meta();
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<string>&} col_names 索引包含的字段名称
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name, const std::vector<std::string> &col_names, Context *context)
{
    if (!db_.is_table(tab_name))
        throw TableNotFoundError(tab_name);

    TabMeta &tab = db_.get_table(tab_name);

    // 查找是否已经存在该索引
    if (!tab.is_index(col_names))
    {
        throw IndexNotFoundError(tab_name, col_names);
    }

    // 删除索引文件
    auto ix_name = ix_manager_->get_index_name(tab_name, col_names);
    auto ih = ihs_.at(ix_name).get();
    for (int i = 0; i < ih->get_page_num(); ++i)
        buffer_pool_manager_->delete_page(PageId{ih->get_fd(), i});
    ix_manager_->close_index(ihs_[ix_name].get());
    ix_manager_->destroy_index(tab_name, col_names);
    ihs_.erase(ix_name);

    // 从表元数据中移除索引信息
    auto index_it = tab.get_index_meta(col_names);
    tab.indexes.erase(index_it);

    flush_meta(); // 刷新数据库元数据到磁盘
}

/**
 * @description: 删除索引
 * @param {string&} tab_name 表名称
 * @param {vector<ColMeta>&} 索引包含的字段元数据
 * @param {Context*} context
 */
void SmManager::drop_index(const std::string &tab_name, const std::vector<ColMeta> &cols, Context *context)
{
    std::vector<std::string> col_names;
    for (auto &col : cols)
    {
        col_names.emplace_back(col.name);
    }
    drop_index(tab_name, col_names, context);
}

/**
 * @description: 显示指定表的索引信息并输出到 output.txt 文件中
 * @param {string&} tab_name 表名称
 * @param {Context*} context
 */
void SmManager::show_index(const std::string &tab_name, Context *context)
{
    if (!db_.is_table(tab_name))
        throw TableNotFoundError(tab_name);

    TabMeta &tab = db_.get_table(tab_name);

    std::fstream outfile;
    outfile.open("output.txt", std::ios::out | std::ios::app);
    RecordPrinter printer(3);

    for (auto &index : tab.indexes)
    {
        std::string index_info = "(";
        for (size_t i = 0; i < index.col_num - 1; ++i)
        {
            index_info += index.cols[i].name;
            if (index.col_num > 1)
                index_info += ",";
        }
        index_info += index.cols[index.col_num - 1].name + ")";
        outfile << "| " << tab_name << " | unique | " << index_info << " |\n";
        printer.print_record({tab_name, "unique", index_info}, context);
    }

    outfile.close();
}