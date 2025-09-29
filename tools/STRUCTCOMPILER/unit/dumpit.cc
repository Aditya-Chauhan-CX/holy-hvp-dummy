// (c) Holly Australia Pty Ltd 2010

#include "dumpit.h"
#include <iostream>
#include <iomanip>

// ------------------------------------------------------------------------
void dumpit(const char* name,
            const void* msg,
            int msg_size)
{
   std::cout << name << ": \n";
   const char* buffer = reinterpret_cast<const char*>(msg);
   for (int i = 0; i < msg_size; ++i) {
      std::cout << " " << std::hex << std::setw(2) << std::setfill('0')
                << (((unsigned int)(((char*)buffer)[i])) &0xff);
   }
   std::cout << "\n";
}
