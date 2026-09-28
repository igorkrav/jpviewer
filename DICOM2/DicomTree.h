#pragma once

#include "DicomTag.h"
#include "Tree.h"

class DicomTree
    : public KDcmTree
{
public:
    DicomTree* FindTag(DWORD tag);
    /*
    {
        if (children().size() > 0)
        {
            std::vector<KTree<KDicomTag>*>::iterator it;
            for (it = children().begin(); it != children().end(); it++)
            {
                KDcmTree* ptree = *it;
                if (ptree) {
                    if (!ptree->empty())
                    {
                        if (ptree->data().tag() == tag)
                            return ptree->pdata();
                    }
                }
                return nullptr;
            }
        }
        return nullptr;
    }*/
};

