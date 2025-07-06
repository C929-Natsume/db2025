// /* Copyright (c) 2023 Renmin University of China
// RMDB is licensed under Mulan PSL v2.
// You can use this software according to the terms and conditions of the Mulan PSL v2.
// You may obtain a copy of Mulan PSL v2 at:
//         http://license.coscl.org.cn/MulanPSL2
// THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
// EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
// MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
// See the Mulan PSL v2 for more details. */

// #include "rm_scan.h"
// #include "rm_file_handle.h"

// /**
//  * @brief 初始化file_handle和rid
//  * @param file_handle
//  */
// RmScan::RmScan(const RmFileHandle *file_handle) : file_handle_(file_handle)
// {
//     // Todo:
//     // 初始化file_handle和rid（指向第一个存放了记录的位置）
//     int max_n = file_handle->file_hdr_.num_records_per_page;
//     if (file_handle->file_hdr_.num_pages == 1)
//     {
//         rid_.slot_no = max_n;
//         rid_.page_no = 0;
//         return;
//     }
//     for (int i = 1; i < file_handle->file_hdr_.num_pages; ++i)
//     {
//         rid_.page_no = i;
//         RmPageHandle scanhead_page_handle = file_handle->fetch_page_handle(rid_.page_no);
//         int slot_no = Bitmap::first_bit(true, scanhead_page_handle.bitmap, file_handle->file_hdr_.num_records_per_page);
//         if (slot_no == file_handle->file_hdr_.num_records_per_page)
//         {
//             continue;
//         }
//         else
//         {
//             rid_.page_no = i;
//             rid_.slot_no = slot_no;
//             break;
//         }
//     }
// }

// /**
//  * @brief 找到文件中下一个存放了记录的位置
//  */
// void RmScan::next()
// {
//     // Todo:
//     // 找到文件中下一个存放了记录的非空闲位置，用rid_来指向这个位置
//     int flag = 0;
//     int init = rid_.page_no;
//     for (int i = rid_.page_no; i < file_handle_->file_hdr_.num_pages; ++i)
//     {
//         rid_.page_no = i;
//         RmPageHandle scannext_page_handle = file_handle_->fetch_page_handle(rid_.page_no);
//         int slot_no = -1;
//         if (i == init)
//         {
//             slot_no = Bitmap::next_bit(true, scannext_page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page, rid_.slot_no);
//         }
//         else
//         {
//             slot_no = Bitmap::first_bit(true, scannext_page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page);
//         }
//         if (slot_no != file_handle_->file_hdr_.num_records_per_page)
//         {
//             rid_.page_no = i;
//             rid_.slot_no = slot_no;
//             flag = 1;
//             break;
//         }
//     }
//     if (flag == 0)
//     {

//         rid_.page_no = file_handle_->file_hdr_.num_pages;
//         rid_.slot_no = file_handle_->file_hdr_.num_records_per_page;
//     }
// }

// /**
//  * @brief ​ 判断是否到达文件末尾
//  */
// bool RmScan::is_end() const
// {
//     // Todo: 修改返回值

//     return rid_.page_no == file_handle_->file_hdr_.num_pages && rid_.slot_no == file_handle_->file_hdr_.num_records_per_page;
// }

// /**
//  * @brief RmScan内部存放的rid
//  */
// Rid RmScan::rid() const
// {
//     return rid_;
// }

/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "rm_scan.h"
#include "rm_file_handle.h"

/**
 * @brief 初始化file_handle和rid
 * @param file_handle
 */
RmScan::RmScan(const RmFileHandle *file_handle) : file_handle_(file_handle)
{
    // 初始化file_handle和rid（指向第一个存放了记录的位置）
    rid_.page_no = 1; // 从第一个数据页开始
    rid_.slot_no = -1;
    next(); // 找到第一个有效的记录位置
}

/**
 * @brief 找到文件中下一个存放了记录的位置
 */
void RmScan::next()
{
    while (rid_.page_no < file_handle_->file_hdr_.num_pages)
    {
        RmPageHandle page_handle = file_handle_->fetch_page_handle(rid_.page_no);
        int next_slot = Bitmap::next_bit(true, page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page, rid_.slot_no);
        file_handle_->buffer_pool_manager_->unpin_page({file_handle_->fd_, rid_.page_no}, false);
        if (next_slot < file_handle_->file_hdr_.num_records_per_page)
        {
            rid_.slot_no = next_slot;
            return;
        }
        // 移动到下一页
        rid_.page_no++;
        rid_.slot_no = -1;
    }
    // 如果没有找到有效的记录，设置为文件结束
    rid_.page_no = RM_NO_PAGE;
}

/**
 * @brief ​ 判断是否到达文件末尾
 */
bool RmScan::is_end() const { return rid_.page_no == RM_NO_PAGE; }

/**
 * @brief RmScan内部存放的rid
 */
Rid RmScan::rid() const
{
    return rid_;
}