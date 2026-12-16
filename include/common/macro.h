/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_MACRO_H
#define RVISS_COMMON_MACRO_H

/* 用于 X-macro 表驱动代码生成。 */
#define CONCAT_TEMP(x, y) x##y
#define CONCAT(x, y) CONCAT_TEMP(x, y)

#define MAP(c, f) c(f)
#endif /* RVISS_COMMON_MACRO_H */
