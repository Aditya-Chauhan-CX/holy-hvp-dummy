// (c) Holly Australia Pty Ltd 2010

#include "binary.h"
#include <gtest/gtest.h>

#include <string.h>

// ------------------------------------------------------------------------

const char msgBinaryVal[] = {
   /* blob.size  */  0x00, 0x00, 0x00, 0x04,
   /* blob.val   */  0x12, 0x34, 0x56, 0x78
};


const char val_str[] = { 0x12, 0x34, 0x56, 0x78 };


static
Binary* makeBinary(const char* str, int len)
{
   Binary* b = (Binary*)calloc(1,sizeof(Binary));
   b->blob.size = len;
   b->blob.value = (unsigned char*)malloc(b->blob.size);
   memcpy(b->blob.value, str, b->blob.size);
   return b;
}

static
void destroyBinary(Binary* b)
{
   if (b != nullptr) {
      free(b->blob.value);
      free(b);
   }
}


static
bool is_equal_Binary(const Binary* b1, const Binary* b2)
{
   if ((b1 == nullptr) && (b2 == nullptr)) return true;
   if (b1 == nullptr) return false;
   if (b2 == nullptr) return false;
   if (b1->blob.size != b2->blob.size) return false;

   return (memcmp(b1->blob.value, b2->blob.value, b1->blob.size) == 0);
}


// ------------------------------------------------------------------------


TEST(t_g1, binary_val_encode)
{
   Binary* b = makeBinary(val_str, sizeof(val_str));
   void* buffer = calloc(1, 1000);

   int msg_size = encode_Binary_Message(b, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgBinaryVal), msg_size);
   EXPECT_EQ(0, memcmp(msgBinaryVal, buffer, msg_size));
   free(buffer);
   destroyBinary(b);
}

// ------------------------------------------------------------------------
// DECODING


// Val
TEST(t_g1, binary_val_decode)
{
   Binary* bref = makeBinary(val_str, sizeof(val_str));
   Binary b = {0};
   int n = decode_Binary_Message(&b, (unsigned char*)msgBinaryVal);
   EXPECT_EQ(sizeof(msgBinaryVal), n);

   EXPECT_TRUE(is_equal_Binary(&b, bref));

   free(b.blob.value);
   destroyBinary(bref);
}
