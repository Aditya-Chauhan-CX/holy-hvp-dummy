#include "arr.h"
#include <gtest/gtest.h>


TEST(arr, charEncodeAsString)
{
  // Although the array field is length 4, we treat it
  // as a c-string with max strlen 3. There has to be
  // a terminating null
  ArrChar v = { {'a', 'b'} };

  // And consequently, the serialisation is only three bytes
  // long, instead of four.
  const char msgArrChar[] = { '\x61', '\x62', '\x00' };
  void* buffer = calloc(1, 1000);
  int msg_size = encode_ArrChar_Message(&v, (unsigned char*)buffer, 1000);
  EXPECT_EQ(sizeof(msgArrChar), msg_size);
  EXPECT_EQ(0, memcmp(msgArrChar, buffer, msg_size));
  free(buffer);
}


TEST(arr, charDecodeAsString)
{
  ArrChar v {};
  const char msgArrChar[] = { '\x61', '\x62', '\x00' };
  const int n = decode_ArrChar_Message(&v, (unsigned char*)msgArrChar);
  EXPECT_EQ(sizeof(msgArrChar), n);
  EXPECT_STREQ("ab", v.a);
}
