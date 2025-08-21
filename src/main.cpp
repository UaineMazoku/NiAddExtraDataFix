#include <ranges>
#include <xbyak/xbyak.h>

struct PluginOffset {
  const char *version;
  uint32_t timeDateStamp;
  uintptr_t offset;
  std::vector<uint8_t> expected;
};

struct Plugin {
  const char *name;
  std::vector<PluginOffset> offsets;
};

static Plugin plugins[] = {
    {
        "skee64.dll",
        {
            {"0.4.19.16",
             0x65B4092C,
             0x144DA0,
             {0x40, 0x53, 0x41, 0x57, 0x48, 0x83, 0xec, 0x28, 0x4c, 0x8b, 0xfa,
              0x48, 0x8b, 0xd9, 0xf0, 0xff, 0x42, 0x08}},
            {"0.4.19.16_3", // Unofficial partial fix version
             0x66367F30,
             0x144470,
             {0x40, 0x53, 0x41, 0x57, 0x48, 0x83, 0xec, 0x28, 0x4c, 0x8b, 0xfa,
              0x48, 0x8b, 0xd9, 0xf0, 0xff, 0x42, 0x08}},
        },
    },
};

struct Patch : Xbyak::CodeGenerator {
  Patch() {
    bool (RE::NiObjectNET::*insertExtraData)(RE::NiExtraData *) =
        &RE::NiObjectNET::InsertExtraData;

    Xbyak::Label callPtr;

    jmp(ptr[rip + callPtr]);
    int3();
    L(callPtr);
    dq(*(std::uintptr_t *)(&insertExtraData));
  }
};

static Patch patch{};

static void InstallPatch(Plugin &plugin) {
  logs::info("Checking for {}", plugin.name);

  auto hModule = reinterpret_cast<std::uintptr_t>(GetModuleHandle(plugin.name));

  if (hModule) {
    logs::info("{} loaded at {:x}", plugin.name, hModule);
  } else {
    logs::info("{} not loaded", plugin.name);
    return;
  }

  auto dosHeader = reinterpret_cast<IMAGE_DOS_HEADER *>(hModule);
  if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE) {
    logs::error("Invalid DOS header");
    return;
  }

  auto ntHeaders = reinterpret_cast<IMAGE_NT_HEADERS64 *>(
      reinterpret_cast<uint8_t *>(dosHeader) + dosHeader->e_lfanew
  );
  if (ntHeaders->Signature != IMAGE_NT_SIGNATURE) {
    logs::error("Invalid NT header");
    return;
  }
  auto timeDateStamp = ntHeaders->FileHeader.TimeDateStamp;

  logs::info("TimeDateStamp: {}", timeDateStamp);

  auto p = std::find_if(
      std::begin(plugin.offsets), std::end(plugin.offsets),
      [timeDateStamp](const PluginOffset &p) {
        return p.timeDateStamp == timeDateStamp;
      }
  );

  if (p == std::end(plugin.offsets)) {
    logs::warn(
        "No patch found for {} with TimeDateStamp: {}", plugin.name,
        timeDateStamp
    );
    return;
  }

  logs::info("Found patch for {} v{}", plugin.name, p->version);

  std::span<const uint8_t> code(
      reinterpret_cast<const uint8_t *>(hModule + p->offset), p->expected.size()
  );

  if (!std::ranges::equal(code, p->expected)) {
    logs::warn("{} not matched", plugin.name);
    logs::warn("Expected: {}", p->expected);
    logs::warn("Found:    {}", code);
    return;
  }

  logs::info("patching {}", plugin.name);
  REL::safe_write(hModule + p->offset, patch.getCode(), patch.getSize());
}

static void InstallPatches() {
  logs::info("Installing patches...");

  for (auto &plugin : plugins) {
    InstallPatch(plugin);
  }

  logs::info("Patch installation complete.");
}

static void SKSEMessageHandler(SKSE::MessagingInterface::Message *message) {
  switch (message->type) {
  case SKSE::MessagingInterface::kPostLoad:
    InstallPatches();
    break;
  default:
    break;
  }
}

SKSEPluginLoad(const SKSE::LoadInterface *a_skse) {
  SKSE::Init(a_skse);

  const auto msgIntf = SKSE::GetMessagingInterface();

  msgIntf->RegisterListener("SKSE", SKSEMessageHandler);

  return true;
}
