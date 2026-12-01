#!/bin/bash
# -------------------------------------------------------------------------
# This file is part of the MindStudio project.
# Copyright (c) 2025 Huawei Technologies Co.,Ltd.
#
# MindStudio is licensed under Mulan PSL v2.
# You can use this software according to the terms and conditions of the Mulan PSL v2.
# You may obtain a copy of Mulan PSL v2 at:
#
#          http://license.coscl.org.cn/MulanPSL2
#
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
# EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
# MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
# See the Mulan PSL v2 for more details.
# -------------------------------------------------------------------------


REAL_PATH=$(realpath "$0")
BIN_PATH=$(dirname ${REAL_PATH})
TOOL_PATH=$(realpath ${BIN_PATH}/../)
LIB_PATH=$(realpath ${TOOL_PATH}/lib)

if [ -z "$LD_LIBRARY_PATH" ]; then
    export LD_LIBRARY_PATH="${LIB_PATH}"
else
    export LD_LIBRARY_PATH="${LIB_PATH}:${LD_LIBRARY_PATH}"
fi

concat_path="/usr/share/terminfo:/etc/terminfo:/lib/terminfo"
if [ -z "$TERMINFO" ]; then
    export TERMINFO="$concat_path"
else
    export TERMINFO="$concat_path:${TERMINFO}"
fi

${BIN_PATH}/msdebug.bin "$@"
