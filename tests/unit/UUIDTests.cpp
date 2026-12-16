#include <doctest/doctest.h>

#include <Zyklon/Core/UUID.h>

#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>

using Zyklon::UUID;

TEST_CASE("UUID uniqueness, value construction, hashing, and fmt formatting")
{
	SUBCASE("generated UUIDs are unique in an unordered_set")
	{
		constexpr std::size_t count = 256;
		std::unordered_set<UUID> seen;
		seen.reserve(count);
		for (std::size_t i = 0; i < count; ++i) {
			seen.insert(UUID());
		}
		CHECK(seen.size() == count);
	}

	SUBCASE("value construction round-trips through uint64_t, map, and fmt")
	{
		const uint64_t values[] = {
			0ULL,
			42ULL,
			0xCAFEBABE12345678ULL,
			std::numeric_limits<uint64_t>::max(),
		};

		std::unordered_map<UUID, std::string> labels;
		for (uint64_t v : values) {
			UUID id(v);
			UUID copy(id);
			CHECK(static_cast<uint64_t>(id) == v);
			CHECK(static_cast<uint64_t>(copy) == v);
			CHECK(std::hash<UUID>{}(id) == static_cast<std::size_t>(v));
			CHECK(fmt::format("{}", id) == std::to_string(v));
			labels[id] = "v_" + std::to_string(v);
		}

		CHECK(labels.size() == 4);
		CHECK(labels.at(UUID(0xCAFEBABE12345678ULL)) ==
			  "v_" + std::to_string(0xCAFEBABE12345678ULL));

		// Overwrite existing entry via a newly constructed equal-value UUID.
		labels[UUID(42ULL)] = "updated";
		CHECK(labels.size() == 4);
		CHECK(labels.at(UUID(42ULL)) == "updated");
	}
}
