#pragma once

namespace ueopt {
// Zero means DXGI does not report a usable dedicated VRAM size.
int QueryDedicatedVramMb();
// Conservative optional suggestion; never applied to game settings automatically.
int SuggestTexturePool(int dedicated_mb);
}
