# DR1 Color modulation acceptance

Run from a firmware projection that includes the drum layer:

```sh
sh tests/drum_engine/run_patch_acceptance.sh build/drum-patch-acceptance
```

The runner extracts the complete current `Sound::maySourcePatchToParam` method and compiles it against bounded host
stand-ins. It checks active and inactive DR1, Kit velocity and Note policy, non-DR1 subtractive and ring-mod modes, and
the existing FM behavior. A negative control removes the DR1 exception and confirms that active DR1 is rejected.

This checks dispatch and acceptance, not the real parameter manager, patcher, voice rendering or device input. A separate
production-linked Sound host check is useful for those integrations; this fixture has no dependency on later layers.
