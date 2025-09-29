// (c) Holly Australia Pty Ltd 2010

#include "atom.h"
#include <limits>
#include <gtest/gtest.h>

// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_char_equal_zero)
{
   AtomChar a = {0};
   AtomChar b = {0};

   EXPECT_EQ(0, compare_AtomChar_Message(&a, &b));
}

TEST(t_g1, compare_atom_char_greater)
{
   AtomChar a = {1};
   AtomChar b = {0};

   EXPECT_EQ(+1, compare_AtomChar_Message(&a, &b));
}

TEST(t_g1, compare_atom_char_lessthen)
{
   AtomChar a = {0};
   AtomChar b = {1};

   EXPECT_EQ(-1, compare_AtomChar_Message(&a, &b));
}


TEST(t_g1, compare_atom_char_maxless)
{
   AtomChar a = { std::numeric_limits<char>::min()};
   AtomChar b = { std::numeric_limits<char>::max()};

   EXPECT_EQ(-1, compare_AtomChar_Message(&a, &b));
}

TEST(t_g1, compare_atom_char_maxgreater)
{
   AtomChar a = { std::numeric_limits<char>::max()};
   AtomChar b = { std::numeric_limits<char>::min()};

   EXPECT_EQ(+1, compare_AtomChar_Message(&a, &b));
}

// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_short_equal_zero)
{
   AtomShort a = {0};
   AtomShort b = {0};

   EXPECT_EQ(0, compare_AtomShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_short_greater)
{
   AtomShort a = {1};
   AtomShort b = {0};

   EXPECT_EQ(+1, compare_AtomShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_short_lessthen)
{
   AtomShort a = {0};
   AtomShort b = {1};

   EXPECT_EQ(-1, compare_AtomShort_Message(&a, &b));
}


TEST(t_g1, compare_atom_short_maxless)
{
   AtomShort a = { std::numeric_limits<short>::min()};
   AtomShort b = { std::numeric_limits<short>::max()};

   EXPECT_EQ(-1, compare_AtomShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_short_maxgreater)
{
   AtomShort a = { std::numeric_limits<short>::max()};
   AtomShort b = { std::numeric_limits<short>::min()};

   EXPECT_EQ(+1, compare_AtomShort_Message(&a, &b));
}

// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_long_equal_zero)
{
   AtomLong a = {0};
   AtomLong b = {0};

   EXPECT_EQ(0, compare_AtomLong_Message(&a, &b));
}

TEST(t_g1, compare_atom_long_greater)
{
   AtomLong a = {1};
   AtomLong b = {0};

   EXPECT_EQ(+1, compare_AtomLong_Message(&a, &b));
}

TEST(t_g1, compare_atom_long_lessthen)
{
   AtomLong a = {0};
   AtomLong b = {1};

   EXPECT_EQ(-1, compare_AtomLong_Message(&a, &b));
}


TEST(t_g1, compare_atom_long_maxless)
{
   AtomLong a = { std::numeric_limits<long>::min()};
   AtomLong b = { std::numeric_limits<long>::max()};

   EXPECT_EQ(-1, compare_AtomLong_Message(&a, &b));
}

TEST(t_g1, compare_atom_long_maxgreater)
{
   AtomLong a = { std::numeric_limits<long>::max()};
   AtomLong b = { std::numeric_limits<long>::min()};

   EXPECT_EQ(+1, compare_AtomLong_Message(&a, &b));
}

// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_float_equal_zero)
{
   AtomFloat a = {0};
   AtomFloat b = {0};

   EXPECT_EQ(0, compare_AtomFloat_Message(&a, &b));
}

TEST(t_g1, compare_atom_float_greater)
{
   AtomFloat a = {1};
   AtomFloat b = {0};

   EXPECT_EQ(+1, compare_AtomFloat_Message(&a, &b));
}

TEST(t_g1, compare_atom_float_lessthen)
{
   AtomFloat a = {0};
   AtomFloat b = {1};

   EXPECT_EQ(-1, compare_AtomFloat_Message(&a, &b));
}


TEST(t_g1, compare_atom_float_maxless)
{
   AtomFloat a = { std::numeric_limits<float>::min()};
   AtomFloat b = { std::numeric_limits<float>::max()};

   EXPECT_EQ(-1, compare_AtomFloat_Message(&a, &b));
}

TEST(t_g1, compare_atom_float_maxgreater)
{
   AtomFloat a = { std::numeric_limits<float>::max()};
   AtomFloat b = { std::numeric_limits<float>::min()};

   EXPECT_EQ(+1, compare_AtomFloat_Message(&a, &b));
}

// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_double_equal_zero)
{
   AtomDouble a = {0};
   AtomDouble b = {0};

   EXPECT_EQ(0, compare_AtomDouble_Message(&a, &b));
}

TEST(t_g1, compare_atom_double_greater)
{
   AtomDouble a = {1};
   AtomDouble b = {0};

   EXPECT_EQ(+1, compare_AtomDouble_Message(&a, &b));
}

TEST(t_g1, compare_atom_double_lessthen)
{
   AtomDouble a = {0};
   AtomDouble b = {1};

   EXPECT_EQ(-1, compare_AtomDouble_Message(&a, &b));
}


TEST(t_g1, compare_atom_double_maxless)
{
   AtomDouble a = { std::numeric_limits<double>::min()};
   AtomDouble b = { std::numeric_limits<double>::max()};

   EXPECT_EQ(-1, compare_AtomDouble_Message(&a, &b));
}

TEST(t_g1, compare_atom_double_maxgreater)
{
   AtomDouble a = { std::numeric_limits<double>::max()};
   AtomDouble b = { std::numeric_limits<double>::min()};

   EXPECT_EQ(+1, compare_AtomDouble_Message(&a, &b));
}


// ------------------------------------------------------------------------

TEST(t_g1, compare_atom_unsigned_short_equal_zero)
{
   AtomUnsignedShort a = {0};
   AtomUnsignedShort b = {0};

   EXPECT_EQ(0, compare_AtomUnsignedShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_unsigned_short_greater)
{
   AtomUnsignedShort a = {1};
   AtomUnsignedShort b = {0};

   EXPECT_EQ(+1, compare_AtomUnsignedShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_unsigned_short_lessthen)
{
   AtomUnsignedShort a = {0};
   AtomUnsignedShort b = {1};

   EXPECT_EQ(-1, compare_AtomUnsignedShort_Message(&a, &b));
}


TEST(t_g1, compare_atom_unsigned_short_maxless)
{
   AtomUnsignedShort a = { std::numeric_limits<unsigned short>::min()};
   AtomUnsignedShort b = { std::numeric_limits<unsigned short>::max()};

   EXPECT_EQ(-1, compare_AtomUnsignedShort_Message(&a, &b));
}

TEST(t_g1, compare_atom_unsigned_short_maxgreater)
{
   AtomUnsignedShort a = { std::numeric_limits<unsigned short>::max()};
   AtomUnsignedShort b = { std::numeric_limits<unsigned short>::min()};

   EXPECT_EQ(+1, compare_AtomUnsignedShort_Message(&a, &b));
}
