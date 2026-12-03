/*
 * -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2025 Huawei Technologies Co.,Ltd.
 *
 * MindStudio is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 * -------------------------------------------------------------------------
 */

#ifdef MS_DEBUGGER
#ifndef LLDB_TARGET_PROCESS_STATUS_H
#define LLDB_TARGET_PROCESS_STATUS_H


namespace lldb_private {

class ProcessStatus {
public:
    ProcessStatus(ProcessStatus const &) = delete;

    ProcessStatus &operator=(ProcessStatus const &) = delete;
public:
    static ProcessStatus &Instance() {
        static ProcessStatus inst;
        return inst;
    }

    void SetStatus(bool stop_in_device) {
        m_stop_in_device = stop_in_device;
    }

    bool IsStopInDevice() const {
        return m_stop_in_device;
    }

protected:
    ProcessStatus(void) = default;

    ~ProcessStatus(void) = default;

private:
    bool m_stop_in_device{false};
};
} // namespace lldb_private

#endif
#endif
