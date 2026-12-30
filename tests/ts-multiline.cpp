#include "../SimpleIni.h"
#include "gtest/gtest.h"
#include <algorithm>

class TestMultiline : public ::testing::Test {
protected:
  void SetUp() override;

protected:
  CSimpleIniA ini;
};

void TestMultiline::SetUp() {
  ini.SetUnicode();
  ini.SetMultiLine(true);
}

// Test basic multiline value
TEST_F(TestMultiline, TestBasicMultiline) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "Line 1\n"
                      "Line 2\n"
                      "Line 3\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  ASSERT_NE(value, nullptr);

  std::string expected = "Line 1\nLine 2\nLine 3";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiline with different end tags
TEST_F(TestMultiline, TestDifferentEndTags) {
  std::string input = "[section]\n"
                      "key1 = <<<EOF\n"
                      "content1\n"
                      "EOF\n"
                      "key2 = <<<MARKER\n"
                      "content2\n"
                      "MARKER\n"
                      "key3 = <<<123\n"
                      "content3\n"
                      "123\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  ASSERT_STREQ(ini.GetValue("section", "key1"), "content1");
  ASSERT_STREQ(ini.GetValue("section", "key2"), "content2");
  ASSERT_STREQ(ini.GetValue("section", "key3"), "content3");
}

// Test multiline with empty content
TEST_F(TestMultiline, TestMultilineEmpty) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  ASSERT_NE(value, nullptr);
  // With a blank line between tags, result should be a single newline
  ASSERT_STREQ(value, "");
}

// Test multiline where the end tag immediately follows the start tag. The value
// must be empty, and not contain the end tag or any of the following entries.
TEST_F(TestMultiline, TestMultilineNoContent) {
  std::string inputs[] = {
      "[section]\nkey1 = <<<END\nEND\nkey2 = value2\n",
      "[section]\r\nkey1 = <<<END\r\nEND\r\nkey2 = value2\r\n",
      "[section]\nkey2 = value2\nkey1 = <<<END\nEND"};
  for (const std::string &input : inputs) {
    SCOPED_TRACE(input);
    ini.Reset();
    ASSERT_EQ(ini.LoadData(input), SI_OK);
    EXPECT_STREQ(ini.GetValue("section", "key1"), "");
    EXPECT_STREQ(ini.GetValue("section", "key2"), "value2");
  }
}

// Test multiline with leading/trailing empty lines
TEST_F(TestMultiline, TestMultilineEmptyLines) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "\n"
                      "content\n"
                      "\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  std::string expected = "\ncontent\n";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiline with special characters
TEST_F(TestMultiline, TestMultilineSpecialChars) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "Line with = equals\n"
                      "Line with # hash\n"
                      "Line with ; semicolon\n"
                      "Line with [brackets]\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  std::string expected = "Line with = equals\n"
                         "Line with # hash\n"
                         "Line with ; semicolon\n"
                         "Line with [brackets]";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiline with end tag appearing in content
TEST_F(TestMultiline, TestMultilineEndTagInContent) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "This line has END in it\n"
                      "  END with leading spaces\n"
                      "END with trailing text after\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  // Only exact match of END on its own line should end the multiline
  std::string expected = "This line has END in it\n"
                         "  END with leading spaces\n"
                         "END with trailing text after";
  ASSERT_STREQ(value, expected.c_str());
}

#define MULTILINE "Line 1\nLine 2\nLine 3"
TEST_F(TestMultiline, TestSetValueMultiline) {
  SI_Error rc = ini.SetValue("section", "key", MULTILINE);
  ASSERT_EQ(rc, SI_INSERTED);
  ASSERT_STREQ(ini.GetValue("section", "key"), MULTILINE);

  std::string output;
  rc = ini.Save(output);
  ASSERT_EQ(rc, SI_OK);
  output.erase(std::remove(output.begin(), output.end(), '\r'), output.end());

  std::string expect = "[section]\n"
                       "key = <<<END_OF_TEXT\n" MULTILINE "\n"
                       "END_OF_TEXT\n";
  ASSERT_STREQ(expect.c_str(), output.c_str());

  CSimpleIniA reload;
  reload.SetUnicode();
  reload.SetMultiLine(true);
  rc = reload.LoadData(output);
  ASSERT_EQ(rc, SI_OK);
  ASSERT_STREQ(reload.GetValue("section", "key"), MULTILINE);
}

TEST_F(TestMultiline, TestSetValueNewlinesDisabled) {
  CSimpleIniA ini2;
  ini2.SetUnicode();
  ini2.SetMultiLine(false);

  ASSERT_EQ(ini2.SetValue("section", "key", MULTILINE), SI_INSERTED);

  std::string output;
  SI_Error rc = ini2.Save(output);
  ASSERT_EQ(rc, SI_OK);
  output.erase(std::remove(output.begin(), output.end(), '\r'), output.end());

  // Newlines leak into the file and everything after the first line is lost.
  std::string expect = "[section]\n"
                       "key = Line 1\n"
                       "Line 2\n"
                       "Line 3\n";
  ASSERT_STREQ(expect.c_str(), output.c_str());

  CSimpleIniA reload;
  reload.SetUnicode();
  reload.SetMultiLine(false);
  rc = reload.LoadData(output);
  ASSERT_EQ(rc, SI_OK);
  ASSERT_STREQ(reload.GetValue("section", "key"), "Line 1");
  ASSERT_EQ(reload.GetValue("section", "Line 2"), nullptr);
}
#undef MULTILINE

// Test multiline roundtrip
TEST_F(TestMultiline, TestMultilineRoundtrip) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "Line 1\n"
                      "Line 2\n"
                      "Line 3\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  std::string output;
  rc = ini.Save(output);
  ASSERT_EQ(rc, SI_OK);

  // Load it back
  CSimpleIniA ini2;
  ini2.SetUnicode();
  ini2.SetMultiLine(true);
  rc = ini2.LoadData(output);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini2.GetValue("section", "key");
  std::string expected = "Line 1\nLine 2\nLine 3";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiple multiline values
TEST_F(TestMultiline, TestMultipleMultiline) {
  std::string input = "[section]\n"
                      "key1 = <<<END1\n"
                      "Content 1\n"
                      "END1\n"
                      "key2 = regular value\n"
                      "key3 = <<<END3\n"
                      "Content 3\n"
                      "END3\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  ASSERT_STREQ(ini.GetValue("section", "key1"), "Content 1");
  ASSERT_STREQ(ini.GetValue("section", "key2"), "regular value");
  ASSERT_STREQ(ini.GetValue("section", "key3"), "Content 3");
}

// Test multiline without SetMultiLine enabled
TEST_F(TestMultiline, TestMultilineDisabled) {
  CSimpleIniA ini2;
  ini2.SetUnicode();
  ini2.SetMultiLine(false);

  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "line1 = stillhere\n"
                      "END\n"
                      "after = kept\n";

  SI_Error rc = ini2.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  ASSERT_STREQ(ini2.GetValue("section", "key"), "<<<END");
  ASSERT_STREQ(ini2.GetValue("section", "line1"), "stillhere");
  ASSERT_STREQ(ini2.GetValue("section", "after"), "kept");
  ASSERT_EQ(ini2.GetValue("section", "END"), nullptr);
}

#define SPACED " foo "
TEST_F(TestMultiline, TestWhitespaceRoundTrip) {
  ASSERT_EQ(ini.SetValue("section", "key", SPACED), SI_INSERTED);

  std::string output;
  SI_Error rc = ini.Save(output);
  ASSERT_EQ(rc, SI_OK);
  output.erase(std::remove(output.begin(), output.end(), '\r'), output.end());

  std::string expect = "[section]\n"
                       "key = <<<END_OF_TEXT\n" SPACED "\n"
                       "END_OF_TEXT\n";
  ASSERT_STREQ(expect.c_str(), output.c_str());

  CSimpleIniA reload;
  reload.SetUnicode();
  reload.SetMultiLine(true);
  rc = reload.LoadData(output);
  ASSERT_EQ(rc, SI_OK);
  ASSERT_STREQ(reload.GetValue("section", "key"), SPACED);
}

TEST_F(TestMultiline, TestWhitespaceDisabled) {
  CSimpleIniA ini2;
  ini2.SetUnicode();
  ini2.SetMultiLine(false);

  ASSERT_EQ(ini2.SetValue("section", "key", SPACED), SI_INSERTED);

  std::string output;
  SI_Error rc = ini2.Save(output);
  ASSERT_EQ(rc, SI_OK);
  output.erase(std::remove(output.begin(), output.end(), '\r'), output.end());

  CSimpleIniA reload;
  reload.SetUnicode();
  reload.SetMultiLine(false);
  rc = reload.LoadData(output);
  ASSERT_EQ(rc, SI_OK);
  ASSERT_STREQ(reload.GetValue("section", "key"), "foo");
}
#undef SPACED

// Test multiline with tabs and spaces
TEST_F(TestMultiline, TestMultilineWhitespace) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "\tTabbed line\n"
                      "    Spaced line\n"
                      "Mixed\t \twhitespace\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  std::string expected = "\tTabbed line\n    Spaced line\nMixed\t \twhitespace";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiline with Unicode content
TEST_F(TestMultiline, TestMultilineUnicode) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      u8"日本語\n"
                      u8"한국어\n"
                      u8"中文\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  std::string expected = u8"日本語\n한국어\n中文";
  ASSERT_STREQ(value, expected.c_str());
}

// Test very long multiline value
TEST_F(TestMultiline, TestVeryLongMultiline) {
  std::string longContent;
  for (int i = 0; i < 1000; i++) {
    longContent += "Line " + std::to_string(i) + "\n";
  }
  // Remove trailing newline
  if (!longContent.empty() && longContent.back() == '\n') {
    longContent.pop_back();
  }

  ini.SetValue("section", "key", longContent.c_str());

  const char *value = ini.GetValue("section", "key");
  ASSERT_STREQ(value, longContent.c_str());
}

// Test multiline tag with spaces (should be trimmed)
TEST_F(TestMultiline, TestMultilineTagSpaces) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "content\n"
                      "END  \n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  ASSERT_STREQ(value, "content");
}

// Test multiline in empty section
TEST_F(TestMultiline, TestMultilineEmptySection) {
  std::string input = "key = <<<END\n"
                      "content\n"
                      "END\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("", "key");
  ASSERT_STREQ(value, "content");
}

// Test multiline with Windows line endings
TEST_F(TestMultiline, TestMultilineWindowsNewlines) {
  std::string input = "[section]\r\n"
                      "key = <<<END\r\n"
                      "Line 1\r\n"
                      "Line 2\r\n"
                      "END\r\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  const char *value = ini.GetValue("section", "key");
  // Internal representation uses \n
  std::string expected = "Line 1\nLine 2";
  ASSERT_STREQ(value, expected.c_str());
}

// Test multiline followed by another section
TEST_F(TestMultiline, TestMultilineBeforeSection) {
  std::string input = "[section1]\n"
                      "key = <<<END\n"
                      "multiline\n"
                      "content\n"
                      "END\n"
                      "\n"
                      "[section2]\n"
                      "key2 = value2\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);

  ASSERT_STREQ(ini.GetValue("section1", "key"), "multiline\ncontent");
  ASSERT_STREQ(ini.GetValue("section2", "key2"), "value2");
}

// Test malformed multiline (missing end tag)
TEST_F(TestMultiline, TestMalformedMultilineMissingEnd) {
  std::string input = "[section]\n"
                      "key = <<<END\n"
                      "content\n"
                      "[section2]\n";

  SI_Error rc = ini.LoadData(input);
  ASSERT_EQ(rc, SI_OK);
  // Unclosed multiline value consumes the rest of the input; section2 is never opened
  ASSERT_EQ(ini.GetSection("section2"), nullptr);
  ASSERT_STREQ(ini.GetValue("section", "key"), "content\n[section2]\n");
}

// Test multiline with empty tag
TEST_F(TestMultiline, TestMultilineEmptyTag) {
  std::string input = "[section]\n"
                      "key = <<<\n"
                      "content\n"
                      "\n";

  SI_Error rc = ini.LoadData(input);
  // Behavior with empty tag is implementation-defined
  // Just verify it doesn't crash
  ASSERT_EQ(rc, SI_OK);
}

// A value that contains a line equal to the default save tag must still
// round-trip; Save must pick a non-colliding end tag.
TEST_F(TestMultiline, TestEndTagCollisionRoundTrip) {
  const char *value = "before\nEND_OF_TEXT\nafter";
  ASSERT_EQ(ini.SetValue("section", "key", value), SI_INSERTED);

  std::string output;
  SI_Error rc = ini.Save(output);
  ASSERT_EQ(rc, SI_OK);

  CSimpleIniA reload;
  reload.SetUnicode();
  reload.SetMultiLine(true);
  rc = reload.LoadData(output);
  ASSERT_EQ(rc, SI_OK);
  ASSERT_STREQ(reload.GetValue("section", "key"), value);
}

// Quoting must not hide a multiline value from the multiline serializer.
TEST_F(TestMultiline, TestLeadingWhitespaceWithQuotesRoundTrip) {
  const char *values[] = {" first\nsecond",  "\tfirst\nsecond",
                          "\nsecond",        " \n",
                          " first\nsecond ", " first\nEND_OF_TEXT\nlast"};
  for (const char *value : values) {
    SCOPED_TRACE(value);
    ini.SetQuotes(true);
    ASSERT_EQ(ini.SetValue("section", "key", value), SI_INSERTED);

    std::string output;
    ASSERT_EQ(ini.Save(output), SI_OK);
    EXPECT_NE(output.find("key = <<<END_OF_TEXT"), std::string::npos);

    CSimpleIniA reload;
    reload.SetUnicode();
    reload.SetQuotes(true);
    reload.SetMultiLine(true);
    ASSERT_EQ(reload.LoadData(output), SI_OK);
    ASSERT_STREQ(reload.GetValue("section", "key"), value);
    ini.Reset();
  }
}

// A single-line value that starts with "<<<" must not be read back as the
// start of a multiline block.
TEST_F(TestMultiline, TestLeadingMultilineMarkerRoundTrip) {
  const char *values[] = {"<<<", "<<<x", "<<< x", "<<<END_OF_TEXT", "<<<a=b"};
  for (bool quotes : {false, true}) {
    for (const char *value : values) {
      SCOPED_TRACE(value);
      ini.SetQuotes(quotes);
      ASSERT_EQ(ini.SetValue("section", "key", value), SI_INSERTED);

      std::string output;
      ASSERT_EQ(ini.Save(output), SI_OK);

      CSimpleIniA reload;
      reload.SetUnicode();
      reload.SetQuotes(quotes);
      reload.SetMultiLine(true);
      ASSERT_EQ(reload.LoadData(output), SI_OK);
      ASSERT_STREQ(reload.GetValue("section", "key"), value);
      ini.Reset();
    }
  }
}
