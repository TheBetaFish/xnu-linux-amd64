# Third-party notices (Astra 1 candidate)

## macrecovery.py (OpenCorePkg), BSD-3-Clause

`controller/platform.py` verifies the Apple chunklist signature on the device.
Its format checks, the signed range (header and chunk table), the PKCS#1 v1.5
SHA-256 layout, the little-endian signature, the exponent 65537 and the
modulus "Apple EFI ROM public key 1" follow `macrecovery.py` from OpenCorePkg
(reviewed copy: `macrecovery.py`, SHA-256
3023a9b4ca79a5255d93c00f25ab5df37e6f938b729b797d9ecea56184b17aff). The code in
platform.py is an independent implementation; no macrecovery.py source is
shipped. The modulus is a published public key value. The notice below
applies to the material taken over from that file.

    Copyright (c) 2019, vit9696
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice,
       this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its
       contributors may be used to endorse or promote products derived from
       this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
    AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
    ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
    LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.

The local file header was checked on the build host. Confirm the precise upstream revision
and its LICENSE.txt before publication. The reviewed copy names
"Copyright (c) 2019, vit9696". Apple's Recovery files themselves are not
distributed: the owner copies them onto the USB data partition.
