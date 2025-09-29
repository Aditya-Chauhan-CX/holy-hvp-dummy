// (c) Holly Australia Pty Ltd 2010

#include "star.h"
#include <string.h>
#include <gtest/gtest.h>
#include <iostream>


// ------------------------------------------------------------------------
// Can't tell the difference between null string and empty string!

// And in structCompiler, a char* encodes to the exact same form.

const char msgCharStarNull[]  = { 0x00 };
const char msgCharStarEmpty[] = { 0x00 };
const char msgCharStarABC[]   = { 0x41, 0x42, 0x43, 0x00 };
const char msgCharStarUTF8[]  = { '\xC2', '\xB1', '\xCF', '\x80', 0x00 }; // ±π


// ------------------------------------------------------------------------
// ENCODE

TEST(t_g1, charStar_null_encode)
{
   CharStar a = {nullptr};
   void* buffer = calloc(1, 1000);

   int msg_size = encode_CharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgCharStarNull), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarNull, buffer, msg_size));
   free(buffer);
}


TEST(t_g1, charStar_empty_encode)
{
   CharStar a = {nullptr};
   a.s = strdup("");
   void* buffer = calloc(1, 1000);

   int msg_size = encode_CharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgCharStarEmpty), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarEmpty, buffer, msg_size));
   free(buffer);
   free(a.s);
}

TEST(t_g1, charStar_abc_encode)
{
   CharStar a = {nullptr};
   a.s = strdup("ABC");
   void* buffer = calloc(1, 1000);

   int msg_size = encode_CharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgCharStarABC), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarABC, buffer, msg_size));
   //dumpit("msg", buffer, msg_size);
   free(buffer);
   free(a.s);
}


TEST(t_g1, charStar_plusminus_pi_encode)
{
   CharStar a = {nullptr};
   a.s = strdup("±π");
   void* buffer = calloc(1, 1000);

   int msg_size = encode_CharStar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgCharStarUTF8), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarUTF8, buffer, msg_size));
   //dumpit("msg", buffer, msg_size);
   free(buffer);
   free(a.s);
}


// ------------------------------------------------------------------------
// DECODE

TEST(t_g1, charStar_null_decode)
{
   CharStar a = {nullptr};
   void* buffer = const_cast<char*>(msgCharStarNull);

   int msg_size = decode_CharStar_Message(&a, (unsigned char*)buffer);

   EXPECT_EQ(sizeof(msgCharStarNull), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarNull, buffer, msg_size));
}


TEST(t_g1, charStar_empty_decode)
{
   CharStar a = {nullptr};
   void* buffer = const_cast<char*>(msgCharStarNull);

   int msg_size = decode_CharStar_Message(&a, (unsigned char*)buffer);
   EXPECT_EQ(sizeof(msgCharStarEmpty), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarEmpty, buffer, msg_size));

   free(a.s);
}

TEST(t_g1, charStar_abc_decode)
{
   CharStar a = {nullptr};
   void* buffer = const_cast<char*>(msgCharStarABC);

   int msg_size = decode_CharStar_Message(&a, (unsigned char*)buffer);
   EXPECT_EQ(sizeof(msgCharStarABC), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarABC, buffer, msg_size));

   free(a.s);
}


TEST(t_g1, charStar_plusminus_pi_decode)
{
   CharStar a = {nullptr};
   void* buffer = const_cast<char*>(msgCharStarUTF8);

   int msg_size = decode_CharStar_Message(&a, (unsigned char*)buffer);
   EXPECT_EQ(sizeof(msgCharStarUTF8), msg_size);
   EXPECT_EQ(0, memcmp(msgCharStarUTF8, buffer, msg_size));

   free(a.s);
}
