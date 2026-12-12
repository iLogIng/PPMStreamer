#pragma once

#include <fstream>

namespace pnmstream
{

enum class OpenMode
{
    // 只读文件
    Read = std::ios::binary | std::ios::in,
    // 更改文件
    Alter = std::ios::binary | std::ios::in | std::ios::out,
    // 写文件
    Write = std::ios::binary | std::ios::out | std::ios::trunc
};  // enum class OpenMode

} // namespace pnmstream
