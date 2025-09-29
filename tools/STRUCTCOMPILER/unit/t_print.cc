// (c) Holly Australia Pty Ltd 2011

#include "kitchen_sink.h"
#include <gtest/gtest.h>

TEST(t_ks, print_kitchen_sink)
{
   KitchenSink k = {
      5,
      { 'a', 257, 123000, 3.14, 24.96 },
   };

   for (int i = 0; i < 5; ++i) {
      short* s = (short*)calloc(1, sizeof(short));
      *s = i*3;
      AddLinkedList(&k.ss, s);
   }

   for (int i = 0; i < 8; ++i) {
      AtomChar* a = (AtomChar*)calloc(1, sizeof(AtomChar));
      a->c = 'A' + i*3;
      AddLinkedList(&k.molecule, a);
   }

   EXPECT_EQ(0, print_KitchenSink_Message(&k, "sink", stdout, 0));

   free_KitchenSink_Message(&k);
}
