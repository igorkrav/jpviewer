// memstream.h: interface for the memstream class.
//
//////////////////////////////////////////////////////////////////////

#pragma once
#include <string>

class KMemstream  
{
public:
	KMemstream();
    KMemstream(const char* fname);
    KMemstream(BYTE* _buffer,int _bufferlength, bool littleEndian);
	virtual ~KMemstream();

    bool    isData() { return (nullptr != m_pBuffer); }

    void        Normalize();

    int         getPointer();
    int         read();
    int         seek(int loc);
    int         skip(int len);
    void        readFully(char* bytes, int byteslength);   
    int         read(char* bytes, int off, int len);
    bool        isEOF();
    int         getInt();
    int         getShort();
    int64_t     getLong();
    int         getByte();
    double      getDouble();
    double      getFloat();
    bool        getString(std::string& str, int length);

    int     getLength();
    int     getRestLength();
    void    DeatachBuffer(); 
    BYTE*   getBuffer(); 
    DWORD   read_n_bytes(int n);
    void    PeplaceCharacter(BYTE ch);
    bool    ReadFileData(const char* FileName);

    std::string m_FileName;

private:
    int     m_pointer;
    BYTE*   m_pBuffer;
    bool    m_bWasAllocated;    // is buffer allocated here (must be deleted)
    int     m_bufferlength;
    bool    m_littleEndian;
};

