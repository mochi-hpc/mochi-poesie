/*
 * (C) 2026 The University of Chicago
 *
 * See COPYRIGHT in top-level directory.
 */
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_all.hpp>
#include "Ensure.hpp"
#include <poesie/Provider.hpp>
#include <optional>
#include <vector>

TEST_CASE("Provider move-construction", "[provider]") {

    auto engine = thallium::engine("na+sm", THALLIUM_SERVER_MODE);
    ENSURE(engine.finalize());
    const auto provider_config = R"(
    {
        "vm": {
            "type": "jx9",
            "config": {}
        }
    }
    )";

    std::optional<poesie::Provider> source;
    source.emplace(engine, 42, provider_config);
    const void* source_address = &source.value();
    REQUIRE(static_cast<bool>(engine.top_finalize_callback(source_address)));

    poesie::Provider provider(std::move(*source));
    REQUIRE(static_cast<bool>(provider));
    REQUIRE_FALSE(static_cast<bool>(*source));

    // the finalize callback must now belong to the destination only
    REQUIRE_FALSE(static_cast<bool>(engine.top_finalize_callback(source_address)));
    REQUIRE(static_cast<bool>(engine.top_finalize_callback(&provider)));

    // destroying the moved-from provider must not affect finalization
    source.reset();
    engine.finalize();
    REQUIRE_FALSE(static_cast<bool>(provider));
}

TEST_CASE("Providers in a growing vector", "[provider]") {

    auto engine = thallium::engine("na+sm", THALLIUM_SERVER_MODE);
    ENSURE(engine.finalize());

    // reallocations move-construct the providers, as in examples/server.cpp
    std::vector<poesie::Provider> providers;
    std::vector<const void*> old_addresses;
    for(uint16_t i = 0; i < 8; i++) {
        if(providers.size() == providers.capacity())
            for(auto& p : providers) old_addresses.push_back(&p);
        providers.emplace_back(engine, i, "{}");
    }

    for(auto address : old_addresses) {
        bool in_use = false;
        for(auto& p : providers) in_use = in_use || (address == &p);
        if(!in_use)
            REQUIRE_FALSE(static_cast<bool>(engine.top_finalize_callback(address)));
    }

    engine.finalize();
    for(auto& p : providers) REQUIRE_FALSE(static_cast<bool>(p));
}
