#include "Common.h"
#include "DicomTree.h"

DicomTree* DicomTree::FindTag(DWORD tag)
{
    if (children().size() > 0)
    {
        std::vector<KTree<KDicomTag>*>::iterator it;
        for (it = children().begin(); it != children().end(); it++)
        {
            DicomTree* ptree = static_cast<DicomTree*>(*it);
            if (ptree) {
                if (!ptree->empty())
                {
                    if (ptree->data().tag() == tag)
                        return ptree;
                }
            }
            return nullptr;
        }
    }
    return nullptr;
}
