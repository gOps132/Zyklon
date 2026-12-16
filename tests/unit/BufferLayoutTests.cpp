#include <doctest/doctest.h>

#include <Zyklon/Renderer/Buffer.h>

using Zyklon::BufferElement;
using Zyklon::BufferLayout;
using Zyklon::ShaderDataType;

TEST_CASE("BufferLayout computes stride, offsets, and component counts")
{
	SUBCASE("interleaved scalar and vector attributes")
	{
		BufferLayout layout{
			{ShaderDataType::Float3, "a_Position", false},
			{ShaderDataType::Float2, "a_TexCoord", false},
			{ShaderDataType::Float4, "a_Color", true},
			{ShaderDataType::Int, "a_EntityID", false},
			{ShaderDataType::Bool, "a_Visible", false},
		};

		const auto &elements = layout.getElements();
		REQUIRE(elements.size() == 5);

		CHECK(elements[0].name == "a_Position");
		CHECK(elements[0].size == 12);
		CHECK(elements[0].offset == 0);
		CHECK(elements[0].getComponentCount() == 3);
		CHECK_FALSE(elements[0].normalized);

		CHECK(elements[1].size == 8);
		CHECK(elements[1].offset == 12);
		CHECK(elements[1].getComponentCount() == 2);

		CHECK(elements[2].size == 16);
		CHECK(elements[2].offset == 20);
		CHECK(elements[2].getComponentCount() == 4);
		CHECK(elements[2].normalized);

		CHECK(elements[3].size == 4);
		CHECK(elements[3].offset == 36);
		CHECK(elements[3].getComponentCount() == 1);

		CHECK(elements[4].size == 1);
		CHECK(elements[4].offset == 40);
		CHECK(elements[4].getComponentCount() == 1);

		CHECK(layout.getStride() == 41);

		uint32_t iterated_count = 0;
		for (const auto &el : layout) {
			(void)el;
			++iterated_count;
		}
		CHECK(iterated_count == 5);
	}

	SUBCASE("matrix and integer vector attributes")
	{
		BufferLayout layout{
			{ShaderDataType::Mat3, "a_NormalMat", false},
			{ShaderDataType::Mat4, "a_ModelMat", false},
			{ShaderDataType::Int3, "a_Indices", false},
		};

		const auto &elements = layout.getElements();
		REQUIRE(elements.size() == 3);

		CHECK(elements[0].size == 36);
		CHECK(elements[0].offset == 0);
		CHECK(elements[0].getComponentCount() == 9);

		CHECK(elements[1].size == 64);
		CHECK(elements[1].offset == 36);
		CHECK(elements[1].getComponentCount() == 16);

		CHECK(elements[2].size == 12);
		CHECK(elements[2].offset == 100);
		CHECK(elements[2].getComponentCount() == 3);

		CHECK(layout.getStride() == 112);
	}

	SUBCASE("empty layout has zero stride")
	{
		BufferLayout empty{};
		CHECK(empty.getElements().empty());
		CHECK(empty.getStride() == 0);
		CHECK(empty.begin() == empty.end());
	}
}
