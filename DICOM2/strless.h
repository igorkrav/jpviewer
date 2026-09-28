#pragma once

class strless {
   public:
      bool operator() (const char* first, const char* second ) const  { 
         return (_stricmp(first,second) < 0); 
      }
};
