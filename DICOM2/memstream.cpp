// KMemstream.cpp: implementation of the KMemstream class.
//
//////////////////////////////////////////////////////////////////////

#include "Common.h"
#include "memstream.h"
#include <string>
#include <cstring>
#include <iostream>
#include <fstream>
#include <cstddef>
#include <filesystem>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

KMemstream::KMemstream()
    : m_bWasAllocated(false)
    , m_littleEndian (true)
    , m_pBuffer (nullptr)
    , m_bufferlength (0)
    , m_pointer (0)
{
}

KMemstream::KMemstream(BYTE* buffer, int bufferlength, bool littleEndian)
    : m_bWasAllocated(false)
    , m_littleEndian (littleEndian)
    , m_pBuffer (buffer)
    , m_bufferlength (bufferlength)
    , m_pointer (0)
{
}

KMemstream::KMemstream(const char* fname)
    : m_bWasAllocated(false)
    , m_littleEndian (true)
    , m_pBuffer (nullptr)
    , m_bufferlength (0)
    , m_pointer (0)
{
    if (!ReadFileData(fname))
    {
    }
}

void KMemstream::DeatachBuffer()
{
    m_pBuffer = nullptr;
}

bool KMemstream::ReadFileData(const char* FileName)
{
    m_FileName = FileName;

    std::filesystem::path filePath(FileName);
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        return 0;
    }

    // Get the current position (which is the end of the file, yielding the size)
    m_bufferlength = static_cast<int> (file.tellg());

    // Seek back to the beginning to start reading
    file.seekg(0, std::ios::beg);

    // Allocate a vector buffer of the exact required size
    m_bWasAllocated = true;

    m_pBuffer = new BYTE[m_bufferlength];

    // Read the contents as a continuous block of raw bytes
    if (!file.read(reinterpret_cast<char*>(m_pBuffer), m_bufferlength)) {
        delete [] m_pBuffer;
        m_bWasAllocated = false;
        m_pBuffer = nullptr;
        m_bufferlength = 0;

        return false;
    }

    return true;
}

KMemstream::~KMemstream()
{
   if(m_pBuffer != nullptr && m_bWasAllocated)
      delete [] m_pBuffer;
   m_pBuffer = nullptr;
}

int KMemstream::getPointer()
{
    return m_pointer;
}
int KMemstream::read()
{
    int b = 0;
    if(!isEOF())
    {
      b = m_pBuffer[m_pointer]&0xff;
      m_pointer++;
    }
    else
        return -1;
    return b;
}

int KMemstream::seek(int loc)
{
    if(loc < 0)
		m_pointer = 0;
    else 
        m_pointer = loc;
    if(isEOF())
       m_pointer = -1;
    return m_pointer;
}

int KMemstream::skip(int len)
{
    m_pointer += len;
    if(isEOF() && m_pointer != m_bufferlength)
       m_pointer = -1;
    //if (m_pointer < 0)
    //   m_pointer = 0;
    return m_pointer;
} 

void KMemstream::readFully(char* bytes, int byteslength)
{
   	int read = 0;
	int len = byteslength;
	if((len + m_pointer) > m_bufferlength)
		len = m_bufferlength - m_pointer;

    std::memcpy( bytes, m_pBuffer + m_pointer, len );

    m_pointer += len;
} 
int KMemstream::read(char* bytes, int off, int totallen)
{
    if(bytes == nullptr || off < 0 || totallen < 0)
       return -1;
    if(totallen == 0)
       return 0;
    if((totallen + m_pointer) > m_bufferlength)
        totallen = m_bufferlength - m_pointer;
    if(!isEOF())
    {
        std::memcpy(bytes+off,m_pBuffer+m_pointer,totallen);
         m_pointer = m_pointer+totallen;
    }
    else
       return -1;
   
    return totallen;
}

bool KMemstream::isEOF()
{
    return (0 > m_pointer) ||(m_pointer >= m_bufferlength);
}
int KMemstream::getLength()
{
   return m_bufferlength;
}
int KMemstream::getRestLength()
{
   return m_bufferlength - m_pointer;
}
int KMemstream::getByte()
{
    if (isEOF())
        return -1;

	int b1 = (m_pBuffer[m_pointer++]&0xFF);
	return b1;
}
int KMemstream::getInt()
{
	DWORD b1 = read();
	DWORD b2 = read();
	DWORD b3 = read();
	DWORD b4 = read();
    if(b1 == -1 || b2 == -1)
        return -1;

	if(m_littleEndian)
	   return ((b4 << 24) | (b3 << 16) | (b2 << 8) | (b1 << 0));
	else
	   return ((b1 << 24) | (b2 << 16) | (b3 << 8) | b4);
}

int KMemstream::getShort()
{
	DWORD b1 = read();
	DWORD b2 = read();
    if(b1 == -1 || b2 == -1)
        return -1;
	if (m_littleEndian)
		return ((b2 << 8) | b1);
	else
		return ((b1 << 8) | b2); 
}

int64_t KMemstream::getLong()
{
	DWORD b1 = read();
	DWORD b2 = read();
	DWORD b3 = read();
	DWORD b4 = read();
    uint64_t  b5 = read();
    uint64_t  b6 = read();
    uint64_t  b7 = read();
    uint64_t  b8 = read();
    if(b1 == -1 || b2 == -1)
        return -1;
	
	if (m_littleEndian)
		return ((b8 << 56) | (b7 << 48) | (b6 << 40) | (b5 << 32)|(b4 << 24) | (b3 << 16) | (b2 << 8) | (b1 << 0));
	else
		return ((b1 << 24) | (b2 << 16) | (b3 << 8) | b4 | (b5 << 32) | (b6 << 40) | (b7 << 48) | (b8 << 56));
}

double KMemstream::getDouble()
{
	DWORD b1 = read();
	DWORD b2 = read();
	DWORD b3 = read();
	DWORD b4 = read();
	uint64_t  b5 = read();
	uint64_t  b6 = read();
	uint64_t  b7 = read();
	uint64_t  b8 = read();
    if(b1 == -1 || b2 == -1)
        return -1.0;
	
	uint64_t  ul;
	if (m_littleEndian)
		ul = ((b8 << 56) | (b7 << 48) | (b6 << 40) | (b5 << 32)|(b4 << 24) | (b3 << 16) | (b2 << 8) | (b1 << 0));
	else
		ul = ((b1 << 24) | (b2 << 16) | (b3 << 8) | b4 | (b5 << 32) | (b6 << 40) | (b7 << 48) | (b8 << 56));

	double* d = (double*) (&ul);

	return *d;
}

double KMemstream::getFloat()
{
	DWORD b1 = read();
	DWORD b2 = read();
	DWORD b3 = read();
	DWORD b4 = read();
    if(b1 == -1 || b2 == -1)
        return -1.0;
	
	ULONG ul;
	if (m_littleEndian)
		ul = ((b4 << 24) | (b3 << 16) | (b2 << 8) | (b1 << 0));
	else
		ul = ((b1 << 24) | (b2 << 16) | (b3 << 8) | b4);

	float* d = (float*) (&ul);

	return (double) (*d);
}

BYTE* KMemstream::getBuffer()
{
    return m_pBuffer; 
}

/* reads n bytes (0 <= n <= 4) from the input stream */

DWORD KMemstream::read_n_bytes(int n)
{
    if (n>4)
        n=4;
    DWORD m = 0;
    int i;
    for(i=0; i<n; i++ )
        m = (m<<8)|read();
    return m;
}

void KMemstream::PeplaceCharacter(BYTE ch)
{
   m_pBuffer[--m_pointer] = ch;
}

// if position is odd - shift by 1 right
void KMemstream::Normalize()
{
    if (m_pointer&1)
    {
        m_pointer++;
        //if (m_bufferlength
    }
}

bool KMemstream::getString(std::string& str, int length)
{
    if (m_pointer + length > m_bufferlength)
        return false;

    std::string s( reinterpret_cast<char const*>(m_pBuffer+m_pointer), length ) ;
    str = s;
    m_pointer += length;

    return true;
}

