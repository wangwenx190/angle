#pragma once

#include <zlib.h>
#include <limits>

namespace angle
{
// A gzip stream adds twelve bytes compared to zlib's default wrapper.
inline uLong GzipBound(uLong size)
{
    return compressBound(size) + 12;
}

inline int CompressGzip(Bytef *dest, uLong *capacity, const Bytef *data, uLong size, int level)
{
    z_stream stream = {};
    int result = deflateInit2(&stream, level, Z_DEFLATED, MAX_WBITS + 16, 8, Z_DEFAULT_STRATEGY);
    if (result != Z_OK)
        return result;
    stream.next_in = const_cast<Bytef *>(data);
    stream.avail_in = size;
    stream.next_out = dest;
    stream.avail_out = *capacity;
    result = deflate(&stream, Z_FINISH);
    *capacity = stream.total_out;
    deflateEnd(&stream);
    return result == Z_STREAM_END ? Z_OK : (result == Z_OK ? Z_BUF_ERROR : result);
}
}  // namespace angle
