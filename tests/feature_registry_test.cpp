#include "features/feature_registry.hpp"
#include <cassert>
#include <cstring>
#include <iostream>

int main()
{
    using namespace wouff;
    assert(features.size() == static_cast<std::size_t>(feature_id::count));
    for (std::size_t i = 0; i != features.size(); ++i)
    {
        assert(static_cast<std::size_t>(features[i].id) == i);
        assert(!features[i].enabled_by_default);
        assert(!feature_registry::enabled(features[i].id));
        for (std::size_t j = 0; j < i; ++j)
            assert(std::strcmp(features[i].key, features[j].key) != 0);
    }
    assert(!feature_available(feature_id::hitbox_debug));
    feature_registry::set(feature_id::hitbox_debug,true); // old saved profile cannot enable it
    assert(!feature_registry::enabled(feature_id::hitbox_debug));
    assert(!feature_registry::enabled(feature_id::coordinates_hud));
    feature_registry::set(feature_id::coordinates_hud, true);
    assert(feature_registry::enabled(feature_id::coordinates_hud));
    feature_registry::set(feature_id::fly_mode, false);
    assert(!feature_registry::enabled(feature_id::fly_mode));
    feature_registry::set(feature_id::fly_mode, true);
    assert(feature_registry::enabled(feature_id::fly_mode));
    std::cout << "feature registry tests passed\n";
}
