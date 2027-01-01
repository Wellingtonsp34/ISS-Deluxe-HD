// filtro.h : os 8 filtros de imagem do menu. Passam por cima do quadro pronto (campo, placar e telas), antes do menu de opcoes. 0 = sem filtro, nada muda
#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <string>
struct FiltroHD { enum { N = 9 }; ID3D11Device* d = nullptr; ID3D11DeviceContext* c = nullptr; ID3D11Texture2D* t = nullptr; ID3D11ShaderResourceView* s = nullptr; ID3D11VertexShader* vs = nullptr; ID3D11PixelShader* ps[N] = {}; bool ruim[N] = {}; ID3D11Buffer* cb = nullptr; ID3D11SamplerState* sm = nullptr; UINT w = 0, h = 0; DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN;
    static const char* codigo() { return R"(cbuffer C:register(b0){float4 t;float4 k;}Texture2D T:register(t0);SamplerState S:register(s0);struct V{float4 p:SV_Position;float2 u:T;};
V vs(uint i:SV_VertexID){V o;float2 z=float2(i&1,i>>1);o.u=z;o.p=float4(z.x*2-1,1-z.y*2,0,1);return o;}
static const float3 LU=float3(.3,.59,.11);float3 pega(float2 u,float m){return T.SampleLevel(S,u,m).rgb;}float3 pega(float2 u){return T.SampleLevel(S,u,0).rgb;}
float acaso(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
float grao(float2 p){return acaso(floor(p/k.z)+k.y*float2(17,31))+acaso(floor(p/k.z)+k.y*float2(41,13)+7)-1;}
float3 brilho(float2 u){return pega(u,3)*.4+pega(u,4.5)*.35+pega(u,6)*.25;}
float beirada(float2 u,float f){float2 z=u-.5;return 1-dot(z,z)*f;}
float3 nitido(float2 u,float f){float2 p=t.xy*k.z;float3 c=pega(u),v=(pega(u+float2(p.x,0))+pega(u-float2(p.x,0))+pega(u+float2(0,p.y))+pega(u-float2(0,p.y)))*.25;return max(0,c+(c-v)*f);}
// linhas da tela: feixe mais fino no escuro e mais grosso no claro, em numero inteiro de pontos para nao dar ondas
float3 tubo(float2 u,float2 px,float masc){float a=k.w,y=u.y/t.y,l=floor(y/a),o=(y-(l+.5)*a)/a;float2 uc=float2(u.x,(l+.5)*a*t.y);float2 e=float2(t.x*k.z*1.1,0);float3 c=pega(u)*.42+(pega(uc)*2+pega(uc-e)+pega(uc+e))*.145;
float3 b=lerp(5.2,1.7,saturate(c*1.1))*o;b=exp(-b*b);c=c*b*1.46+brilho(u)*.15;float g=fmod(px.x/max(1,round(k.z)),3);float3 m=g<1?float3(1.12,.94,.94):g<2?float3(.94,1.12,.94):float3(.94,.94,1.12);return c*lerp(1,m,masc);}
float4 ps(V i):SV_Target{float2 u=i.u,px=i.p.xy;float3 c;
#if MODO==1
c=tubo(u,px,.55);c*=beirada(u,.22);
#elif MODO==2
float2 z=u*2-1;z*=1+float2(.022,.034)*(z.yx*z.yx)*1.0+.004;u=z*.5+.5;float2 b=min(u,1-u)/t.xy;float r=36*k.z;float2 q=max(r-b,0);float dentro=saturate((r-length(q))/(1.5*k.z));if(dentro<=0)return float4(.012,.012,.014,1);c=tubo(u,px,.9);c*=beirada(u,.62)*1.06;c+=float3(.035,.038,.045)*smoothstep(.75,0,length((u-float2(.24,.13))*float2(1,1.7)));c*=dentro;
#elif MODO==3
c=nitido(u,.30);float l=dot(c,LU),s_=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b));c=lerp(l.xxx,c,1+.55*(1-s_*.75));c=lerp(c,c*c*(3-2*saturate(c)),.28);c+=max(brilho(u)-.55,0)*.18;
#elif MODO==4
c=pega(u);c=1-(1-saturate(c))*(1-saturate(max(brilho(u)-.42,0)*.75));float l=dot(c,LU);c=lerp(l.xxx,c,.86);c=lerp(c,c*c*(3-2*saturate(c)),.46);c*=lerp(float3(.86,1.01,1.13),float3(1.09,1.0,.86),smoothstep(.10,.72,l));c+=float3(.010,.016,.024);c+=grao(px)*.030*(1-l*.6);c*=beirada(u,.62);
#elif MODO==5
float2 p=float2(t.x*k.z,0);float3 a=nitido(u,.75);float l=dot(a,LU);float3 m=(pega(u-p*3)+pega(u-p*1.5)+pega(u)+pega(u+p*1.5)+pega(u+p*3))*.2;c=l+(m-dot(m,LU))*1.10;c=c*.93+.032;c*=float3(.985,1.0,1.025);float y=floor(px.y/max(1,round(k.z)));c*=fmod(y,2)<1?1.0:.955;
#elif MODO==6
c=pega(u);float l=dot(c,LU);float3 e=pow(saturate(c),1.42)*float3(.74,.86,1.12);e=lerp(dot(e,LU).xxx*float3(.86,.96,1.18),e,.84);c=lerp(e,c,smoothstep(.72,.98,min(c.r,min(c.g,c.b))));c+=max(brilho(u)-.40,0)*float3(.55,.66,.85)*.75;float2 z=(u-float2(.5,.52))*float2(1,1.05);c*=1.06-dot(z,z)*.72;
#elif MODO==7
float a=max(2,round(3*k.z));float2 q=floor(px/a),uc=(q+.5)*a*t.xy;c=pega(uc,log2(a)*.55)*.55+pega(uc)*.45;float l=dot(c,LU);c=lerp(l.xxx,c,1.12);static const float BY[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};float d=(BY[(int)fmod(q.y,4)*4+(int)fmod(q.x,4)]+.5)/16-.5;c=floor(saturate(c)*31+.5+d*.9)/31;
#else
c=nitido(u,.22);float l=dot(c,float3(.34,.52,.14));l+=max(dot(brilho(u),LU)-.5,0)*.22;l=saturate(l*1.16);l=lerp(l,l*l*(3-2*saturate(l)),.36);l+=grao(px)*.042*(1-l*.5);c=l*float3(1.015,1.0,.965);c*=beirada(u,.55);
#endif
return float4(saturate(c),1);})"; }
    bool abre(ID3D11Device* D, ID3D11DeviceContext* X, int m) { d = D; c = X; if (ruim[m]) return false; if (ps[m] && vs) return true; ruim[m] = true; ID3DBlob *a = nullptr, *e = nullptr; const char* z = codigo(); const std::string n = std::to_string(m); const D3D_SHADER_MACRO M[2] = { { "MODO", n.c_str() }, { nullptr, nullptr } }; if (!vs) { if (FAILED(D3DCompile(z, strlen(z), nullptr, M, nullptr, "vs", "vs_5_0", 0, 0, &a, &e))) return false; d->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &vs); a->Release(); a = nullptr;
            D3D11_BUFFER_DESC b{ 32, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 }; d->CreateBuffer(&b, nullptr, &cb); D3D11_SAMPLER_DESC q{}; q.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; q.AddressU = q.AddressV = q.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP; q.MaxLOD = 99; d->CreateSamplerState(&q, &sm); }
        if (FAILED(D3DCompile(z, strlen(z), nullptr, M, nullptr, "ps", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &a, &e))) { if (e) { erro = (char*)e->GetBufferPointer(); e->Release(); } return false; } d->CreatePixelShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &ps[m]); a->Release(); ruim[m] = !(vs && ps[m] && cb && sm); return !ruim[m]; } std::string erro;
    void passa(ID3D11Device* D, ID3D11DeviceContext* X, ID3D11RenderTargetView* rt, int W, int H, int m, double seg) { if (m < 1 || m >= N || !rt || !abre(D, X, m)) return; ID3D11Resource* r = nullptr; rt->GetResource(&r); if (!r) return; ID3D11Texture2D* o = nullptr; r->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&o); r->Release(); if (!o) return; D3D11_TEXTURE2D_DESC q; o->GetDesc(&q);
        if (!t || q.Width != w || q.Height != h || q.Format != f) { if (s) s->Release(); if (t) t->Release(); s = nullptr; t = nullptr; w = q.Width; h = q.Height; f = q.Format; D3D11_TEXTURE2D_DESC n{}; n.Width = w; n.Height = h; n.MipLevels = 8; n.ArraySize = 1; n.Format = f; n.SampleDesc.Count = 1; n.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET; n.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS; if (SUCCEEDED(d->CreateTexture2D(&n, nullptr, &t))) d->CreateShaderResourceView(t, nullptr, &s); } if (!s) { o->Release(); return; }
        c->OMSetRenderTargets(0, nullptr, nullptr); c->CopySubresourceRegion(t, 0, 0, 0, 0, o, 0, nullptr); o->Release(); if (m != 5) c->GenerateMips(s); const float e = std::max(1.f, H / 1080.f), g[8] = { 1.f / W, 1.f / H, 0, 0, (float)m, (float)((long long)(seg * 24) % 977), e, (float)std::max(3, (int)lroundf(H / 270.f)) }; c->UpdateSubresource(cb, 0, nullptr, g, 0, 0); D3D11_VIEWPORT vp{ 0, 0, (float)W, (float)H, 0, 1 }; c->RSSetViewports(1, &vp); c->OMSetRenderTargets(1, &rt, nullptr); c->OMSetBlendState(nullptr, nullptr, ~0u); c->IASetInputLayout(nullptr); c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        c->VSSetShader(vs, nullptr, 0); c->PSSetShader(ps[m], nullptr, 0); c->VSSetConstantBuffers(0, 1, &cb); c->PSSetConstantBuffers(0, 1, &cb); c->PSSetSamplers(0, 1, &sm); c->PSSetShaderResources(0, 1, &s); c->Draw(4, 0); ID3D11ShaderResourceView* nu = nullptr; c->PSSetShaderResources(0, 1, &nu); } };
