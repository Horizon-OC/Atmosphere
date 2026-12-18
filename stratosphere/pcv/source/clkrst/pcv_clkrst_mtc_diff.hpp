/*
 * Copyright (c) Atmosphère-NX
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    struct PACKED MtcDiffEntry {
        u16 word_index;
        u32 value;
    };
    static_assert(sizeof(MtcDiffEntry) == 6);

    struct MtcTableDiff {
        const MtcDiffEntry *entries;
        u32 num_entries;
    };

    template <typename Table>
    void ApplyMtcDiff(std::span<Table> tables, std::span<const MtcTableDiff> diffs) {
        AMS_ABORT_UNLESS(tables.size() == diffs.size());
        for (size_t i = 0; i < tables.size(); ++i) {
            u32 *words = reinterpret_cast<u32 *>(std::addressof(tables[i]));

            /* Apply the diffs. */
            for (u32 j = 0; j < diffs[i].num_entries; ++j) {
                const MtcDiffEntry &entry = diffs[i].entries[j];
                AMS_ABORT_UNLESS(entry.word_index < sizeof(Table) / sizeof(u32));
                words[entry.word_index] = entry.value;
            }
        }
    }

}
