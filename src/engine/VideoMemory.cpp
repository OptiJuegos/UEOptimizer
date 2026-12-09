#include "VideoMemory.h"
#include <windows.h>
#include <dxgi.h>
#include <algorithm>
#include <cstddef>

namespace ueopt {
int QueryDedicatedVramMb() {
  // Dynamically load DXGI 1.1 so lack of DXGI never prevents opening UI.
  HMODULE module=LoadLibraryW(L"dxgi.dll");
  if(!module) return 0;
  using CreateFn=HRESULT (WINAPI*)(REFIID,void**);
  const auto create=reinterpret_cast<CreateFn>(
    GetProcAddress(module,"CreateDXGIFactory1"));
  IDXGIFactory1* factory=nullptr;
  if(!create || FAILED(create(__uuidof(IDXGIFactory1),
      reinterpret_cast<void**>(&factory))) || !factory) {
    FreeLibrary(module);
    return 0;
  }
  size_t best=0;
  for(UINT i=0;i<8;++i) {
    IDXGIAdapter1* adapter=nullptr;
    if(FAILED(factory->EnumAdapters1(i,&adapter)) || !adapter) break;
    DXGI_ADAPTER_DESC1 desc{};
    if(SUCCEEDED(adapter->GetDesc1(&desc)) &&
       (desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)==0)
      best=std::max(best,size_t(desc.DedicatedVideoMemory));
    adapter->Release();
  }
  factory->Release();
  FreeLibrary(module);
  return int(std::min<size_t>(best/(1024*1024),65536));
}

int SuggestTexturePool(int dedicated_mb) {
  // This is a conservative optional starting point, not automatic tuning
  // and not an allocation of the GPU's total available memory.
  if(dedicated_mb<1024) return 0;
  const int budget=dedicated_mb/3;
  for(const int size:{4096,2048,1024,512,256})
    if(size<=budget) return size;
  return 0;
}
}
