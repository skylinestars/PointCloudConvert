#pragma once

#include <string>

namespace OfflineAuth {

	static constexpr const char* DEFAULT_LICENSE_PATH = "./license.dat"; // 默认许可证路径

// 验证序列号 - 添加产品ID参数s
bool authorize(const std::string& productId, std::string licensePath = OfflineAuth::DEFAULT_LICENSE_PATH);

} // namespace OfflineAuth 