//
//  SceneConfig.hpp
//  wisteria
//
//  Created by celine on 2026-09-24.
//
#pragma once
#include <string>
#include "platform/scene/SceneEnvironment.hpp"

struct SceneConfig {
    std::string      path;          // empty -> bundled cornell_box.obj
    SceneEnvironment environment;   // copied onto the Scene once it's loaded
    std::string      hdriPath;
};
