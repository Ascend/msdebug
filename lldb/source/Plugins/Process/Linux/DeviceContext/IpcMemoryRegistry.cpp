/*
 * -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2026 Huawei Technologies Co.,Ltd.
 *
 * MindStudio is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE. See the
 * Mulan PSL v2 for more details.
 * -------------------------------------------------------------------------
 */

#ifdef MS_DEBUGGER
#include "IpcMemoryRegistry.h"

#include <iterator>
#include <mutex>

namespace lldb_private {

bool IpcMemoryRegistry::Add(const IpcMemoryRecord &record) {
  if (record.size == 0) {
    return false;
  }
  const uint64_t record_end = record.phys_start + record.size;
  // Reject records whose end address wraps around.
  if (record_end < record.phys_start) {
    return false;
  }

  std::unique_lock<std::shared_mutex> lock(m_mutex);
  auto next = m_records.lower_bound(record.phys_start);

  // Overlap with the following mapping (including a duplicate start address).
  if (next != m_records.end() && record_end > next->second.phys_start) {
    return false;
  }
  // Overlap with the preceding mapping.
  if (next != m_records.begin()) {
    auto prev = std::prev(next);
    if (prev->second.phys_start + prev->second.size > record.phys_start) {
      return false;
    }
  }

  m_records.emplace(record.phys_start, record);
  return true;
}

bool IpcMemoryRegistry::Contains(uint64_t phys_start) const {
  std::shared_lock<std::shared_mutex> lock(m_mutex);
  return m_records.find(phys_start) != m_records.end();
}

bool IpcMemoryRegistry::Remove(uint64_t phys_start, IpcMemoryRecord &removed) {
  std::unique_lock<std::shared_mutex> lock(m_mutex);
  auto it = m_records.find(phys_start);
  if (it == m_records.end()) {
    return false;
  }
  removed = it->second;
  m_records.erase(it);
  return true;
}

bool IpcMemoryRegistry::Translate(uint64_t phys_addr, size_t size,
                                  uint64_t &virt_addr) const {
  return WithMapping(phys_addr, size, [&virt_addr](uint64_t virt) {
    virt_addr = virt;
    return true;
  });
}

void IpcMemoryRegistry::TakeOtherOwners(int32_t new_tgid,
                                        std::vector<IpcMemoryRecord> &records) {
  std::unique_lock<std::shared_mutex> lock(m_mutex);
  for (auto it = m_records.begin(); it != m_records.end();) {
    if (it->second.owner_tgid != new_tgid) {
      records.push_back(it->second);
      it = m_records.erase(it);
    } else {
      ++it;
    }
  }
}

void IpcMemoryRegistry::TakeAll(std::vector<IpcMemoryRecord> &records) {
  std::unique_lock<std::shared_mutex> lock(m_mutex);
  records.reserve(records.size() + m_records.size());
  for (const auto &entry : m_records) {
    records.push_back(entry.second);
  }
  m_records.clear();
}

} // namespace lldb_private

#endif // MS_DEBUGGER
