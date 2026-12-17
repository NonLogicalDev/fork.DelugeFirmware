#include "storage/fx_routing_codec.h"
#include "cppspec.hpp"
#include <string>

namespace fx = deluge::fx_routing;

static std::string validRoutingJson() {
	return R"({"fxRouting":{"version":"1","modules":"2","cables":"1",)"
	       R"("m0_i":"1","m0_t":"0","m0_p":"0","m0_x":"0","m0_y":"0",)"
	       R"("m1_i":"4","m1_t":"3","m1_p":"0","m1_x":"15","m1_y":"0",)"
	       R"("c0_s":"1","c0_o":"1","c0_d":"4","c0_i":"0","c0_g":"-12000","c0_m":"0"}})";
}

static Error readFixture(std::string& input, fx::Patch& patch) {
	JsonDeserializer reader(reinterpret_cast<uint8_t*>(input.data()), input.size());
	if (!reader.match('{') || std::string_view(reader.readNextTagOrAttributeName()) != "fxRouting")
		return Error::FILE_CORRUPTED;
	return fx::readRouting(reader, patch);
}

// clang-format off
describe fx_routing_codec("FX routing codec", $ {
	it("loads a valid route with the production JSON parser", _ {
		auto input = validRoutingJson();
		fx::Patch patch{};
		expect(readFixture(input, patch)).to_equal(Error::NONE);
		expect(patch.moduleCount).to_equal(uint8_t{2});
		expect(patch.cableCount).to_equal(uint8_t{1});
		expect(patch.cables[0].gainMilliDb).to_equal(int32_t{-12000});
	});
	it("rejects malformed values without changing the prior patch", _ {
		for (auto pair : {std::pair{"\"version\":\"1\"", "\"version\":\"2\""},
		                  std::pair{"\"m0_i\":\"1\"", "\"m0_i\":\"1x\""},
		                  std::pair{"\"c0_d\":\"4\"", "\"c0_d\":\"999\""},
		                  std::pair{"\"c0_g\":\"-12000\"", "\"unknown\":\"-12000\""}}) {
			auto input = validRoutingJson();
			input.replace(input.find(pair.first), std::char_traits<char>::length(pair.first), pair.second);
			fx::Patch patch{};
			patch.moduleCount = 99;
			expect(readFixture(input, patch)).to_equal(Error::FILE_CORRUPTED);
			expect(patch.moduleCount).to_equal(uint8_t{99});
		}
	});
});
// clang-format on
CPPSPEC_SPEC(fx_routing_codec)
