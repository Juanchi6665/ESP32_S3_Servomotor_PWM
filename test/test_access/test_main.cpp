// Pruebas de AccessRules: roles de la web y contraseña de Usuario.
#include <unity.h>

#include <string>

#include "AccessRules.h"

void setUp() {}
void tearDown() {}

namespace {

void test_admin_can_everything_user_only_user_routes() {
  TEST_ASSERT_TRUE(access_rules::allowed(Role::User, Role::User));
  TEST_ASSERT_TRUE(access_rules::allowed(Role::User, Role::Admin));
  TEST_ASSERT_TRUE(access_rules::allowed(Role::Admin, Role::Admin));
  TEST_ASSERT_FALSE(access_rules::allowed(Role::Admin, Role::User));
}

void test_parse_role_is_strict() {
  Role r = Role::User;
  TEST_ASSERT_TRUE(access_rules::parseRole("admin", r));
  TEST_ASSERT_TRUE(r == Role::Admin);
  TEST_ASSERT_TRUE(access_rules::parseRole("user", r));
  TEST_ASSERT_TRUE(r == Role::User);
  TEST_ASSERT_FALSE(access_rules::parseRole("Admin", r));
  TEST_ASSERT_FALSE(access_rules::parseRole("", r));
  TEST_ASSERT_FALSE(access_rules::parseRole("admin ", r));
  TEST_ASSERT_FALSE(access_rules::parseRole(nullptr, r));
  TEST_ASSERT_EQUAL_STRING("admin", access_rules::roleName(Role::Admin));
  TEST_ASSERT_EQUAL_STRING("user", access_rules::roleName(Role::User));
}

void test_password_length_counts_characters() {
  TEST_ASSERT_FALSE(access_rules::validUserPassword(""));
  TEST_ASSERT_FALSE(access_rules::validUserPassword("1234567"));  // 7
  TEST_ASSERT_TRUE(access_rules::validUserPassword("12345678"));  // 8
  // 7 caracteres pero 8 bytes ("ñ" son 2 bytes): no llega al mínimo.
  TEST_ASSERT_FALSE(access_rules::validUserPassword("123456\xC3\xB1"));
  TEST_ASSERT_TRUE(access_rules::validUserPassword("1234567\xC3\xB1"));  // 8 caracteres
  const std::string max(128, 'a');
  TEST_ASSERT_TRUE(access_rules::validUserPassword(max.c_str()));
  const std::string tooLong(129, 'a');
  TEST_ASSERT_FALSE(access_rules::validUserPassword(tooLong.c_str()));
  // 128 "ñ" = 256 bytes pero 128 caracteres: vale.
  std::string accents;
  for (int i = 0; i < 128; ++i) accents += "\xC3\xB1";
  TEST_ASSERT_TRUE(access_rules::validUserPassword(accents.c_str()));
}

void test_password_rejects_control_and_bad_utf8() {
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcd\tefgh"));
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcdefgh\n"));
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcd\x7F" "efgh"));
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcdefg\xC3"));          // secuencia cortada
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcdefgh\x80"));         // continuación suelta
  TEST_ASSERT_FALSE(access_rules::validUserPassword("abcdefgh\xC0\xAF"));     // forma larga prohibida
  TEST_ASSERT_TRUE(access_rules::validUserPassword("contrase\xC3\xB1" "a 1"));  // espacios permitidos
  TEST_ASSERT_FALSE(access_rules::validUserPassword(nullptr));
}

}  // namespace

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_admin_can_everything_user_only_user_routes);
  RUN_TEST(test_parse_role_is_strict);
  RUN_TEST(test_password_length_counts_characters);
  RUN_TEST(test_password_rejects_control_and_bad_utf8);
  return UNITY_END();
}
