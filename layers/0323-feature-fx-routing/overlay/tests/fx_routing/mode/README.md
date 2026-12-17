# Routing mode contract test

This host test checks mode parsing, rejection of unknown values, and the interaction between saved mode and the NL
feature flag. It does not test mode persistence, activation, or audio rendering.

From the repository root:

```sh
c++ -std=c++23 -Wall -Wextra -Werror -I layers/0323-feature-fx-routing/overlay/src/deluge \
  layers/0323-feature-fx-routing/overlay/tests/fx_routing/mode/test_mode.cpp -o build/checks/fx-mode-contract
build/checks/fx-mode-contract
```
