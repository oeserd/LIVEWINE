#define COBJMACROS
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>

int main(void)
{
    D3DADAPTER_IDENTIFIER9 identifier;
    IDirect3D9 *d3d;
    HRESULT hr;

    d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d)
    {
        fprintf(stderr, "Direct3DCreate9 failed.\n");
        return 1;
    }

    hr = IDirect3D9_GetAdapterIdentifier(d3d, D3DADAPTER_DEFAULT, 0, &identifier);
    if (FAILED(hr))
    {
        fprintf(stderr, "GetAdapterIdentifier failed: %#x.\n", (unsigned int)hr);
        IDirect3D9_Release(d3d);
        return 2;
    }

    printf("description=%s\nvendor=%04x device=%04x\ndriver=%s\n",
           identifier.Description, identifier.VendorId, identifier.DeviceId, identifier.Driver);
    IDirect3D9_Release(d3d);
    return 0;
}
