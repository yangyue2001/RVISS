/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <autoconf.h>
#include <errno.h>
#include <host/host.h>
#include <limits.h>

#include "../machine/machine.h"
#include "cJSON.h"

/* JSON 数字在 cJSON 中用 double 表示。更宽的地址用十六进制字符串精确读取。 */
static bool board_uint(const cJSON *item, uint64_t *out) {
  if (cJSON_IsNumber(item)) {
    const double n = item->valuedouble;
    if (!(n >= 0 && n <= 9007199254740991.0) || (double)(uint64_t)n != n)
      return false;
    *out = (uint64_t)n;
    return true;
  }
  const char *s = cJSON_GetStringValue(item);
  if (!s || *s < '0' || *s > '9')
    return false;
  const int base = s[0] == '0' && (s[1] == 'x' || s[1] == 'X') ? 16 : 10;
  char *end;
  errno = 0;
  unsigned long long n = strtoull(s, &end, base);
  if (*end || errno == ERANGE)
    return false;
  *out = n;
  return true;
}

static bool board_frequency(const cJSON *field, uint32_t *hz) {
  uint64_t value;
  if (!board_uint(field, &value) || !value || value > UINT32_MAX)
    return false;
  *hz = (uint32_t)value;
  return true;
}

static bool board_name(const cJSON *item, char *dest, size_t capacity) {
  const char *name = cJSON_GetStringValue(item);
  if (!name || !*name || strlen(name) >= capacity)
    return false;
  strcpy(dest, name);
  return true;
}

static const char *read_node(const cJSON *obj, MachineNode *node) {
  const cJSON *type = cJSON_GetObjectItemCaseSensitive(obj, "type");
  if (!board_name(type, node->type, sizeof(node->type)))
    return "设备缺少有效的 type";
  const cJSON *base = cJSON_GetObjectItemCaseSensitive(obj, "base");
  uint64_t base_bits;
  if (!board_uint(base, &base_bits))
    return "无效的设备 base";
  node->base = paddr_from_bits(base_bits);
  const cJSON *field;
  cJSON_ArrayForEach(field, obj) {
    if (cJSON_GetObjectItemCaseSensitive(obj, field->string) != field)
      return "重复的设备字段";
    if (field == type || field == base)
      continue;
    uint64_t value;
    if (strcmp(field->string, "id") == 0) {
      if (!board_name(field, node->id, sizeof(node->id)))
        return "无效的设备 id";
    } else if (strcmp(field->string, "irq") == 0) {
      if (!board_uint(field, &value) || value > UINT_MAX)
        return "无效的 irq";
      node->irq = (unsigned)value;
    } else if (strcmp(field->string, "clock_hz") == 0) {
      if (strcmp(node->type, "uart16550") != 0)
        return "仅 UART 支持 clock_hz";
      if (!board_frequency(field, &node->clock_hz))
        return "无效的 clock_hz";
    } else if (strcmp(field->string, "reg_shift") == 0) {
      if (strcmp(node->type, "uart16550") != 0)
        return "仅 UART 支持 reg_shift";
      if (!board_uint(field, &value) || value > 3)
        return "reg_shift 应为 0..3";
      node->reg_shift = (unsigned)value;
    } else {
      return "未知设备字段，应为 type、id、base、irq、clock_hz 或 reg_shift";
    }
  }
  return NULL;
}

static const char *read_board(const cJSON *root, MachineConfig *cfg) {
  cfg->hart_count = 1;
  uint64_t size = CONFIG_MSIZE;
  cfg->ram_base = paddr_from_bits(CONFIG_MBASE);
  const cJSON *devices = NULL;
  const cJSON *reset_pc = NULL;
  const cJSON *field;
  cJSON_ArrayForEach(field, root) {
    if (cJSON_GetObjectItemCaseSensitive(root, field->string) != field)
      return "重复的板卡字段";
    if (strcmp(field->string, "name") == 0) {
      if (!board_name(field, cfg->name, sizeof(cfg->name)))
        return "无效的板卡 name";
    } else if (strcmp(field->string, "timebase_hz") == 0) {
      if (!board_frequency(field, &cfg->timebase_hz))
        return "无效的 timebase_hz";
    } else if (strcmp(field->string, "console") == 0) {
      if (!board_name(field, cfg->console, sizeof(cfg->console)))
        return "console 应为 UART 实例 id";
    } else if (strcmp(field->string, "harts") == 0) {
      uint64_t count;
      if (!board_uint(field, &count) || !count || count > UINT_MAX)
        return "harts 应为正整数";
      cfg->hart_count = (unsigned)count;
    } else if (strcmp(field->string, "ram_base") == 0) {
      uint64_t base_bits;
      if (!board_uint(field, &base_bits))
        return "无效的 ram_base";
      cfg->ram_base = paddr_from_bits(base_bits);
    } else if (strcmp(field->string, "ram_size") == 0) {
      if (!board_uint(field, &size))
        return "无效的 ram_size";
    } else if (strcmp(field->string, "reset_pc") == 0) {
      reset_pc = field;
    } else if (strcmp(field->string, "devices") == 0) {
      devices = field;
    } else {
      return "未知板卡字段";
    }
  }
  if (!cfg->name[0])
    return "板卡缺少 name";
  if (!size || size > SIZE_MAX || size > UINT64_MAX - paddr_bits(cfg->ram_base))
    return "RAM 区间越界";
  cfg->ram_size = size;
  if (reset_pc) {
    uint64_t reset_bits;
    if (!board_uint(reset_pc, &reset_bits))
      return "无效的 reset_pc";
    cfg->reset_pc = vaddr_from_bits(reset_bits);
  } else {
    if (paddr_bits(cfg->ram_base) > UINT64_MAX - CONFIG_PC_RESET_OFFSET)
      return "复位地址越界";
    cfg->reset_pc =
        vaddr_from_bits(paddr_bits(cfg->ram_base) + CONFIG_PC_RESET_OFFSET);
  }

  if (!cJSON_IsArray(devices))
    return "devices 应为数组";
  const cJSON *dev;
  cJSON_ArrayForEach(dev, devices) {
    if (!cJSON_IsObject(dev))
      return "devices 数组元素应为对象";
    if (cfg->nr_node == MACHINE_NODE_MAX)
      return "设备数超过板卡上限";
    const char *error = read_node(dev, &cfg->node[cfg->nr_node++]);
    if (error)
      return error;
  }
  return NULL;
}

bool host_load_board(const char *path, MachineConfig *cfg) {
  void *data;
  size_t size;
  if (!host_read_file(path, &data, &size)) {
    fprintf(stderr, "无法读取板卡文件 %s\n", path);
    return false;
  }
  const char *end = NULL;
  const char *limit = (const char *)data + size;
  cJSON *root = cJSON_ParseWithLengthOpts(data, size, &end, false);
  const char *error = "无效的 JSON 对象";
  if (cJSON_IsObject(root)) {
    while (end < limit &&
           (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
      end++;
    if (end == limit) {
      *cfg = (MachineConfig){0};
      error = read_board(root, cfg);
    }
  }
  cJSON_Delete(root);
  free(data);
  if (error)
    fprintf(stderr, "%s: %s\n", path, error);
  return error == NULL;
}
