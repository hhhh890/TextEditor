# CMake generated Testfile for 
# Source directory: E:/cpp项目/c++文本编辑器/TextEditor
# Build directory: E:/cpp项目/c++文本编辑器/TextEditor/build-vs18
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(XmlEditorTests "E:/cpp项目/c++文本编辑器/TextEditor/build-vs18/Debug/XmlEditorTests.exe")
  set_tests_properties(XmlEditorTests PROPERTIES  _BACKTRACE_TRIPLES "E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;48;add_test;E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(XmlEditorTests "E:/cpp项目/c++文本编辑器/TextEditor/build-vs18/Release/XmlEditorTests.exe")
  set_tests_properties(XmlEditorTests PROPERTIES  _BACKTRACE_TRIPLES "E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;48;add_test;E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(XmlEditorTests "E:/cpp项目/c++文本编辑器/TextEditor/build-vs18/MinSizeRel/XmlEditorTests.exe")
  set_tests_properties(XmlEditorTests PROPERTIES  _BACKTRACE_TRIPLES "E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;48;add_test;E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(XmlEditorTests "E:/cpp项目/c++文本编辑器/TextEditor/build-vs18/RelWithDebInfo/XmlEditorTests.exe")
  set_tests_properties(XmlEditorTests PROPERTIES  _BACKTRACE_TRIPLES "E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;48;add_test;E:/cpp项目/c++文本编辑器/TextEditor/CMakeLists.txt;0;")
else()
  add_test(XmlEditorTests NOT_AVAILABLE)
endif()
