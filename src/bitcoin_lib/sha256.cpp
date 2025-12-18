#include "sha256.h"
#include <iomanip>
#include <sstream>

#define ROTRIGHT(word, bits) (((word) >> (bits)) | ((word) << (32 - (bits))))
#define CH(x, y, z) (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (ROTRIGHT(x, 2) ^ ROTRIGHT(x, 13) ^ ROTRIGHT(x, 22))
#define EP1(x) (ROTRIGHT(x, 6) ^ ROTRIGHT(x, 11) ^ ROTRIGHT(x, 25))
#define SIG0(x) (ROTRIGHT(x, 7) ^ ROTRIGHT(x, 18) ^ ((x) >> 3))
#define SIG1(x) (ROTRIGHT(x, 17) ^ ROTRIGHT(x, 19) ^ ((x) >> 10))

SHA256::SHA256() : m_blocklen(0), m_bitlen(0)
{
    m_state[0] = 0x6a09e667;
    m_state[1] = 0xbb67ae85;
    m_state[2] = 0x3c6ef372;
    m_state[3] = 0xa54ff53a;
    m_state[4] = 0x510e527f;
    m_state[5] = 0x9b05688c;
    m_state[6] = 0x1f83d9ab;
    m_state[7] = 0x5be0cd19;
}

void SHA256::transform(const uint8_t* chunk)
{
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    uint32_t t1, t2;

    // Create the message schedule
    for (int i = 0; i < 16; i++)
    {
        w[i] = (chunk[i * 4] << 24) |
            (chunk[i * 4 + 1] << 16) |
            (chunk[i * 4 + 2] << 8) |
            (chunk[i * 4 + 3]);
    }

    for (int i = 16; i < 64; i++)
    {
        w[i] = SIG1(w[i - 2]) + w[i - 7] + SIG0(w[i - 15]) + w[i - 16];
    }

    // Initialize working variables
    a = m_state[0];
    b = m_state[1];
    c = m_state[2];
    d = m_state[3];
    e = m_state[4];
    f = m_state[5];
    g = m_state[6];
    h = m_state[7];

    // Compression function main loop
    for (int i = 0; i < 64; i++)
    {
        t1 = h + EP1(e) + CH(e, f, g) + K[i] + w[i];
        t2 = EP0(a) + MAJ(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    // Add the compressed chunk to the current hash value
    m_state[0] += a;
    m_state[1] += b;
    m_state[2] += c;
    m_state[3] += d;
    m_state[4] += e;
    m_state[5] += f;
    m_state[6] += g;
    m_state[7] += h;
}

void SHA256::update(const uint8_t* data, size_t len)
{
    for (size_t i = 0; i < len; i++)
    {
        m_data[m_blocklen++] = data[i];
        if (m_blocklen == BLOCK_SIZE)
        {
            transform(m_data);
            m_bitlen += 512;
            m_blocklen = 0;
        }
    }
}

void SHA256::update(const std::vector<uint8_t>& data)
{
    update(data.data(), data.size());
}

void SHA256::pad()
{
    size_t i = m_blocklen;

    // Pad with 0x80 followed by zeros
    if (m_blocklen < 56)
    {
        m_data[i++] = 0x80;
        while (i < 56)
        {
            m_data[i++] = 0x00;
        }
    }
    else
    {
        m_data[i++] = 0x80;
        while (i < 64)
        {
            m_data[i++] = 0x00;
        }
        transform(m_data);
        memset(m_data, 0, 56);
    }

    // Append length in bits as 64-bit big-endian
    m_bitlen += m_blocklen * 8;
    m_data[63] = m_bitlen;
    m_data[62] = m_bitlen >> 8;
    m_data[61] = m_bitlen >> 16;
    m_data[60] = m_bitlen >> 24;
    m_data[59] = m_bitlen >> 32;
    m_data[58] = m_bitlen >> 40;
    m_data[57] = m_bitlen >> 48;
    m_data[56] = m_bitlen >> 56;
    transform(m_data);
}

std::vector<uint8_t> SHA256::digest()
{
    pad();

    std::vector<uint8_t> hash(DIGEST_SIZE);
    for (int i = 0; i < 8; i++)
    {
        hash[i * 4] = (m_state[i] >> 24) & 0xff;
        hash[i * 4 + 1] = (m_state[i] >> 16) & 0xff;
        hash[i * 4 + 2] = (m_state[i] >> 8) & 0xff;
        hash[i * 4 + 3] = m_state[i] & 0xff;
    }

    return hash;
}

std::string SHA256::toString(const std::vector<uint8_t>& digest)
{
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (uint8_t byte : digest)
    {
        ss << std::setw(2) << static_cast<int>(byte);
    }
    return ss.str();
}

std::vector<uint8_t> SHA256::doubleHash(const uint8_t* data, size_t len)
{
    SHA256 hasher1;
    hasher1.update(data, len);
    std::vector<uint8_t> hash1 = hasher1.digest();

    SHA256 hasher2;
    hasher2.update(hash1);
    return hasher2.digest();
}