#pragma once

#include "WorldAssets.h"

namespace world {

Bytes AddChallenge32Region(ByteView world, ByteView employer);
Bytes AddChallenge32Icon(ByteView icons, ByteView employer);
Bytes ComposeChallenge32Employer(ByteView bundle, ByteView world, ByteView icons,
    Bytes& registeredWorld, Bytes& registeredIcons);

}
