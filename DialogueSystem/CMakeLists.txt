# CMakeList.txt : CMake project for DialogueSystem, include source and define
# project specific logic here.
#

cmake_minimum_required(VERSION 3.31)

# Add source to this project's executable.
add_executable (DialogueSystem)
target_sources(DialogueSystem PUBLIC
	FILE_SET utils TYPE HEADERS
	BASE_DIRS
		"${PROJECT_SOURCE_DIR}/DialogueSystem/utils/"
	FILES
		"utils/PrimitiveTypes.hpp"
		"utils/StringUtils.hpp"
		"utils/Tests.hpp"
		"utils/FileOperations.hpp"
)
target_sources(DialogueSystem PUBLIC
	FILE_SET src TYPE HEADERS
	BASE_DIRS
		"${PROJECT_SOURCE_DIR}/DialogueSystem/src/"
	FILES
		"src/Node.hpp"
		"src/ChoicesEnum.hpp"
		"src/Builder.hpp"
		"src/Parser.hpp"
)
target_sources(DialogueSystem PUBLIC
	"main.cpp"
	"src/Node.cpp"
	"src/Builder.cpp"
	"src/DialogueSequence.cpp"
	"src/Parser.cpp"
	"utils/StringUtils.cpp"
)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET DialogueSystem PROPERTY CXX_STANDARD 23)
endif()

# TODO: Add tests and install targets if needed.
