#pragma once
#include <vector>
#include "DicomTag.h"

template <class T> class KTree
{
public:
    KTree(void)
    {
        m_pData = nullptr;
        m_pChildren = new std::vector<KTree<T>*>();
    }
    //*
    // constructor to keep data
    // bool bData - just to distinguish between KTree(T* pData) constructor
    KTree(T pData,bool bData)
    {
        m_pData = new T(pData);
        m_pChildren = new std::vector<KTree<T>*>();
    }
    //*/
    // constructor to keep pointers
    KTree(T* pData)
    {
        m_pData = pData;
        m_pChildren = new std::vector<KTree<T>*>();
    }
    virtual ~KTree(void)
    {
        for (auto ptr : *m_pChildren)
        {
            delete ptr;
        }
        delete m_pChildren;
        delete m_pData;
    }

    bool empty() const noexcept
    {
        return (nullptr == m_pData);
    }

    T& data()
    {
        return *m_pData;
    }
    T* pdata()
    {
        return m_pData;
    }
    std::vector<KTree<T>*>& children() { return *m_pChildren; }
    std::size_t size() const { return m_pChildren->size(); }

    KTree<T>* AddChild(T* pData)
    {
        KTree<T>* node = new KTree<T>(pData);
        m_pChildren->push_back(node);
        return node;
    }

    KTree<T>* AddChild(T data)
    {
        KTree<T>* node = new KTree<T>(data, true);
        m_pChildren->push_back(node);
        return node;
    }


    KTree<T>* GetChild(int i)
    {
        if (i < (int)m_pChildren->size() && i >= 0)
            return (*m_pChildren)[i];
        return nullptr;
    }

protected:
    T*   m_pData;
    std::vector<KTree<T>*>* m_pChildren;
    
};

