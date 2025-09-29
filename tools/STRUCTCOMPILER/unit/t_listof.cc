// (c) Holly Australia Pty Ltd 2010

#include "listof.h"
#include <gtest/gtest.h>

// ------------------------------------------------------------------------


const char msgListOfCharStar3[] = {
   /* size */ 0x00, 0x00, 0x00, 0x03,
   /* ABC  */ 0x41, 0x42, 0x43, 0x00,
   /* DE   */ 0x44, 0x45, 0x00,
   /* F    */ 0x46, 0x00
};

const char msgListOfCharStar1[] = {
   /* size */ 0x00, 0x00, 0x00, 0x01,
   /* ABC  */ 0x41, 0x42, 0x43, 0x00
};

const char msgListOfCharStar0[] = {
   /* size */ 0x00, 0x00, 0x00, 0x00
};



const char* name3[] = { "ABC", "DE", "F", nullptr };
const char* name1[] = { "ABC", nullptr };
const char* name0[] = { nullptr };


// ------------------------------------------------------------------------

namespace {

void
addName(ListOfCharStar& l, const char* name)
{
   char* cs = strdup(name);
   AddLinkedList(&l.l, cs);
}

void
addAllNames(ListOfCharStar& l, const char** name)
{
   for (const char** n = name; *n != nullptr; ++n)
      addName(l, *n);
}

}

// ------------------------------------------------------------------------

TEST(t_g1, listOfCharStar_3)
{
   ListOfCharStar a;
   bzero(&a, sizeof(a));
   addAllNames(a, name3);

   void* buffer = calloc(1, 1000);
   int msg_size = encode_ListOfCharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgListOfCharStar3), msg_size);
   EXPECT_EQ(0, memcmp(msgListOfCharStar3, buffer, msg_size));
   //dumpit("msg", buffer, msg_size);
   free(buffer);
   free_ListOfCharStar_Message(&a);
}

TEST(t_g1, listOfCharStar_1)
{
   ListOfCharStar a = {nullptr};
   addAllNames(a, name1);

   void* buffer = calloc(1, 1000);
   int msg_size = encode_ListOfCharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgListOfCharStar1), msg_size);
   EXPECT_EQ(0, memcmp(msgListOfCharStar1, buffer, msg_size));
   //dumpit("msg", buffer, msg_size);
   free(buffer);
   free_ListOfCharStar_Message(&a);
}

TEST(t_g1, listOfCharStar_0)
{
   ListOfCharStar a = {nullptr};
   addAllNames(a, name0);

   void* buffer = calloc(1, 1000);
   int msg_size = encode_ListOfCharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgListOfCharStar0), msg_size);
   EXPECT_EQ(0, memcmp(msgListOfCharStar0, buffer, msg_size));
   //dumpit("msg", buffer, msg_size);
   free(buffer);
   free_ListOfCharStar_Message(&a);
}
