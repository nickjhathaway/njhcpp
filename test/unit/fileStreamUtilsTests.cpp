#include <catch_amalgamated.hpp>
#include "njhcpp/files/fileStreamUtils.hpp"

#include <fstream>

using namespace njh;

namespace {
//a fresh temporary directory removed at the end of the test
struct TempDir {
	bfs::path dir_;
	TempDir() :
			dir_(bfs::temp_directory_path() / bfs::unique_path("njhcppTest-%%%%-%%%%")) {
		bfs::create_directories(dir_);
	}
	~TempDir() {
		bfs::remove_all(dir_);
	}
};

void writeFile(const bfs::path & fnp, const std::string & text) {
	std::ofstream out(fnp.string());
	out << text;
}
}  // namespace

TEST_CASE("getLineFieldCounts separates the first line from the rest", "[getLineFieldCounts]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "mat.tab.txt";
	writeFile(fnp, "x\ty\na1\t0\t0\na2\t1\t1\n");
	auto counts = files::getLineFieldCounts(fnp);
	REQUIRE(2 == counts.first);
	REQUIRE(std::vector<uint32_t> { 3, 3 } == counts.second);
}

TEST_CASE("getLineFieldCounts on a file of one line leaves the rest empty", "[getLineFieldCounts]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "one.tab.txt";
	writeFile(fnp, "1\t2\t3\n");
	auto counts = files::getLineFieldCounts(fnp);
	REQUIRE(3 == counts.first);
	REQUIRE(counts.second.empty());
}

TEST_CASE("hasPossibleRowNames is true when the header is one field narrower than the rows",
		"[hasPossibleRowNames]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "rowNames.tab.txt";
	writeFile(fnp, "x\ty\na1\t0\t0\na2\t1\t1\n");
	REQUIRE(files::hasPossibleRowNames(fnp));
}

TEST_CASE("hasPossibleRowNames is false for a matrix of only values", "[hasPossibleRowNames]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "bare.tab.txt";
	writeFile(fnp, "0\t0\n1\t1\n2\t2\n");
	REQUIRE_FALSE(files::hasPossibleRowNames(fnp));
}

TEST_CASE("hasPossibleRowNames is false when the header is wider than the rows",
		"[hasPossibleRowNames]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "wideHeader.tab.txt";
	writeFile(fnp, "a\tb\tc\n0\t0\n1\t1\n");
	REQUIRE_FALSE(files::hasPossibleRowNames(fnp));
}

TEST_CASE("hasPossibleRowNames is false when there are no lines after the first",
		"[hasPossibleRowNames]") {
	TempDir tmp;
	auto oneLine = tmp.dir_ / "one.tab.txt";
	writeFile(oneLine, "1\t2\t3\n");
	REQUIRE_FALSE(files::hasPossibleRowNames(oneLine));

	auto empty = tmp.dir_ / "empty.tab.txt";
	writeFile(empty, "");
	REQUIRE_FALSE(files::hasPossibleRowNames(empty));
}

TEST_CASE("hasPossibleRowNames throws when the rows after the first differ in width",
		"[hasPossibleRowNames]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "ragged.tab.txt";
	writeFile(fnp, "0\t0\n1\t1\t1\n2\t2\n");
	REQUIRE_THROWS_AS(files::hasPossibleRowNames(fnp), std::runtime_error);
}

TEST_CASE("getExpectedNumCol counts a data row, not the header", "[getExpectedNumCol]") {
	TempDir tmp;
	auto withRowNames = tmp.dir_ / "rowNames.tab.txt";
	writeFile(withRowNames, "x\ty\na1\t0\t0\na2\t1\t1\n");
	REQUIRE(3 == files::getExpectedNumCol(withRowNames));

	auto bare = tmp.dir_ / "bare.tab.txt";
	writeFile(bare, "0\t0\n1\t1\n");
	REQUIRE(2 == files::getExpectedNumCol(bare));
}

TEST_CASE("getExpectedNumCol falls back to the first line when it is the only line",
		"[getExpectedNumCol]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "one.tab.txt";
	writeFile(fnp, "1\t2\t3\n");
	REQUIRE(3 == files::getExpectedNumCol(fnp));
}

TEST_CASE("getExpectedNumCol on an empty file is zero rather than reading off the end",
		"[getExpectedNumCol]") {
	TempDir tmp;
	auto fnp = tmp.dir_ / "empty.tab.txt";
	writeFile(fnp, "");
	REQUIRE(0 == files::getExpectedNumCol(fnp));
}
