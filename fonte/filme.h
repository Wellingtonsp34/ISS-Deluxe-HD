// filme.h : toca um filme (abertura) junto com o jogo. Abre com o decodificador do proprio Windows; se nao existir (Windows N), devolve false e o programa mostra a imagem comum
#pragma once
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <map>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <string>
#include <vector>
#include <string.h>
struct Filme {
    typedef std::shared_ptr<std::vector<unsigned char>> QD; std::map<int, QD> fila; std::mutex m; std::condition_variable cv; std::atomic<bool> fim{ false }; int alvo = -1, atual = -1, w = 1920, h = 1080, hh = 1088, total = 0; std::string erro; std::thread th; std::atomic<int> estado{ 0 }; // 0 fechado 1 aberto -1 sem suporte
    ID3D11Device* d = nullptr; ID3D11DeviceContext* c = nullptr; ID3D11Texture2D *ty = nullptr, *tc = nullptr; ID3D11ShaderResourceView *sy = nullptr, *sc = nullptr; ID3D11VertexShader* vs = nullptr; ID3D11PixelShader* ps = nullptr; ID3D11SamplerState* sm = nullptr; ID3D11Buffer* cb = nullptr;
    ~Filme() { fim = true; cv.notify_all(); if (th.joinable()) th.join(); }
    void abre(ID3D11Device* D, ID3D11DeviceContext* C, const std::wstring& arq, int n) { d = D; c = C; total = n; th = std::thread([this, arq] { corre(arq); }); }
    // quadro que o jogo esta mostrando agora
    void pede(int q) { { std::lock_guard<std::mutex> l(m); alvo = q; } cv.notify_one(); }
    void corre(std::wstring arq) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); CoInitializeEx(nullptr, COINIT_MULTITHREADED); HMODULE a = LoadLibraryW(L"mfplat.dll"), b = LoadLibraryW(L"mfreadwrite.dll"); if (!a || !b) { estado = -1; return; }
        auto fS = (HRESULT(WINAPI*)(ULONG, DWORD))GetProcAddress(a, "MFStartup"); auto fT = (HRESULT(WINAPI*)(IMFMediaType**))GetProcAddress(a, "MFCreateMediaType"); auto fR = (HRESULT(WINAPI*)(LPCWSTR, IMFAttributes*, IMFSourceReader**))GetProcAddress(b, "MFCreateSourceReaderFromURL"); IMFSourceReader* r = nullptr; IMFMediaType* t = nullptr;
        if (!fS || !fT || !fR || FAILED(fS(MF_VERSION, 0)) || FAILED(fR(arq.c_str(), nullptr, &r)) || FAILED(fT(&t))) { estado = -1; return; }
        t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); const DWORD V = (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM; if (FAILED(r->SetCurrentMediaType(V, nullptr, t))) { estado = -1; return; } t->Release(); estado = 1; int prox = 0, erros = 0;
        while (!fim) { int al; bool cheio; { std::unique_lock<std::mutex> l(m); cv.wait_for(l, std::chrono::milliseconds(50), [&] { return fim || (alvo >= 0 && prox < std::min(total, alvo + 14)) || (alvo >= 0 && prox > alvo + 40); }); if (fim) break; al = std::max(0, alvo); while (!fila.empty() && fila.begin()->first < al - 2) fila.erase(fila.begin()); while (!fila.empty() && fila.rbegin()->first > al + 40) fila.erase(std::prev(fila.end())); cheio = prox >= std::min(total, al + 14) && prox <= al + 40; }
            if (cheio) continue; if (prox > al + 40 || prox < al - 30) { PROPVARIANT p; memset(&p, 0, sizeof p); p.vt = VT_I8; p.hVal.QuadPart = (LONGLONG)(al * 10000000.0 / 60 + 1000); r->SetCurrentPosition(GUID_NULL, p); }
            DWORD fl = 0; LONGLONG ts = 0; IMFSample* s = nullptr; HRESULT k = r->ReadSample(V, 0, nullptr, &fl, &ts, &s); if (FAILED(k) || (fl & MF_SOURCE_READERF_ENDOFSTREAM)) { prox = total; if (FAILED(k) && ++erros > 20) { estado = -1; break; } if (s) s->Release(); continue; } if (!s) continue; int q = (int)(ts * 60 / 1e7 + .5); prox = q + 1;
            if (q >= al - 1) { IMFMediaBuffer* f = nullptr; if (SUCCEEDED(s->ConvertToContiguousBuffer(&f))) { BYTE* p; DWORD n = 0; if (SUCCEEDED(f->Lock(&p, nullptr, &n))) { auto v = std::make_shared<std::vector<unsigned char>>(p, p + n); f->Unlock(); std::lock_guard<std::mutex> l(m); hh = (int)(n * 2 / 3 / w); fila[q] = v; } f->Release(); } } s->Release(); }
        r->Release(); }
    bool prepara() { static const char* S = R"(cbuffer B:register(b0){float4 r;};Texture2D y:register(t0);Texture2D c:register(t1);SamplerState s:register(s0);struct V{float4 p:SV_Position;float2 u:T;};V vs(uint i:SV_VertexID){V o;float2 q=float2(i&1,i>>1);o.u=q;o.p=float4(q.x*2-1,1-q.y*2,0,1);return o;}
float4 ps(V i):SV_Target{float Y=(y.Sample(s,i.u).r*255-16)/219;float2 k=(c.Sample(s,i.u).rg*255-128)/224;return float4(saturate(float3(Y+1.402*k.y,Y-.344136*k.x-.714136*k.y,Y+1.772*k.x))*r.x,1);})";
        ID3DBlob *b = nullptr, *e = nullptr; if (FAILED(D3DCompile(S, strlen(S), nullptr, nullptr, nullptr, "vs", "vs_4_0", 0, 0, &b, &e))) return false; d->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs); if (FAILED(D3DCompile(S, strlen(S), nullptr, nullptr, nullptr, "ps", "ps_4_0", 0, 0, &b, &e))) return false; d->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps);
        D3D11_TEXTURE2D_DESC t{ (UINT)w, (UINT)h, 1, 1, DXGI_FORMAT_R8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; d->CreateTexture2D(&t, nullptr, &ty); d->CreateShaderResourceView(ty, nullptr, &sy); t.Width /= 2; t.Height /= 2; t.Format = DXGI_FORMAT_R8G8_UNORM; d->CreateTexture2D(&t, nullptr, &tc); d->CreateShaderResourceView(tc, nullptr, &sc);
        D3D11_SAMPLER_DESC q{}; q.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; q.AddressU = q.AddressV = q.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; d->CreateSamplerState(&q, &sm); D3D11_BUFFER_DESC z{ 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 }; d->CreateBuffer(&z, nullptr, &cb); return ty && tc && ps && vs; }
    bool tem(int q) { std::lock_guard<std::mutex> l(m); return fila.count(q) || atual == q || (atual >= 0 && abs(atual - q) < 6); }
    bool desenha(ID3D11RenderTargetView* rt, int W, int H, int q, float luz) { if (estado != 1 || (!ps && !prepara())) return false; QD f; { std::lock_guard<std::mutex> l(m); auto i = fila.upper_bound(q); if (i != fila.begin()) { --i; if (i->first != atual) f = i->second, atual = i->first; } } if (atual < 0) return false;
        if (f && (int)f->size() >= w * hh * 3 / 2) { c->UpdateSubresource(ty, 0, nullptr, f->data(), w, 0); c->UpdateSubresource(tc, 0, nullptr, f->data() + w * hh, w, 0); }
        const float z[4] = { 0, 0, 0, 1 }; c->ClearRenderTargetView(rt, z); float a = std::min(W / 16.f, H / 9.f); D3D11_VIEWPORT v{ (W - a * 16) / 2, (H - a * 9) / 2, a * 16, a * 9, 0, 1 }; c->RSSetViewports(1, &v); c->OMSetRenderTargets(1, &rt, nullptr); c->OMSetBlendState(nullptr, nullptr, ~0u); c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP); float o[4] = { luz, 0, 0, 0 }; c->UpdateSubresource(cb, 0, nullptr, o, 0, 0); c->VSSetShader(vs, nullptr, 0); c->PSSetShader(ps, nullptr, 0); c->PSSetConstantBuffers(0, 1, &cb); c->PSSetSamplers(0, 1, &sm); ID3D11ShaderResourceView* t[2] = { sy, sc }; c->PSSetShaderResources(0, 2, t); c->Draw(4, 0); t[0] = t[1] = nullptr; c->PSSetShaderResources(0, 2, t); return true; }
};
