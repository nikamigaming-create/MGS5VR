// Source identities only. Read each unique package once from the selected
// TPP install. am00_main0_def is already used by the throwable pouch.
using System.Collections.Generic;
using System.IO;
using System;
using System.Linq;

internal static partial class OwnedAssets
{
    static void ImportReloadModels(string game, string destination, Dictionary<string, byte[]> outputs)
    {
        ImportReloadTextures(game, destination, outputs);
        ImportHolsterModels(game, destination, outputs);
        {
            var packages = ReadArchive(Path.Combine(game, "master", "0/00.dat"),
                0x522804015c850c97UL, 0x52280a6f23b06325UL, 0x522873b5df753238UL, 0x5228afda843a0ba7UL,
                0x52290e905be1c21eUL, 0x52292075221c38d3UL, 0x52296686f87b0602UL, 0x52298f8d95f6b1bbUL,
                0x5229f735fe9d9a6eUL, 0x522b5300c4941280UL, 0x522b7d0d58248219UL, 0x522bc7c0484c2944UL,
                0x522be56f435016aeUL);
            AddReloadModel(outputs, destination, packages[0x52292075221c38d3UL],
                "Assets/tpp/weapon/amo/Scenes/am00_main1_def.fmdl", "410f8cfe38bc712bfa179aa57d44109b9d12ba6e853399b0d8cc0bee6662c1a4");
            AddReloadModel(outputs, destination, packages[0x5229f735fe9d9a6eUL],
                "Assets/tpp/weapon/amo/Scenes/am02_main0_def.fmdl", "27c005d1c201c1cd954084d5426b1b28ac21e44ffa406a3db3868eaee2beea26");
            AddReloadModel(outputs, destination, packages[0x522b7d0d58248219UL],
                "Assets/tpp/weapon/amo/Scenes/am02_main4_def.fmdl", "e7ef1ab01a0bbbf3f8811623ec5757a2bafc990875cf833a18479cef26b84e58");
            AddReloadModel(outputs, destination, packages[0x5228afda843a0ba7UL],
                "Assets/tpp/weapon/amo/Scenes/am04_main1_def.fmdl", "24aa5adb343e90e035a4ac8d8df5e5b6b0538531436ae3410f01b0c5503e060f");
            AddReloadModel(outputs, destination, packages[0x522873b5df753238UL],
                "Assets/tpp/weapon/amo/Scenes/am04_main2_def.fmdl", "c64e2c24fd13d557dbe9bb5cb1a50b57e1c44d03c2d74f2f692074c7192c9fdf");
            AddReloadModel(outputs, destination, packages[0x522804015c850c97UL],
                "Assets/tpp/weapon/amo/Scenes/am05_main0_def.fmdl", "159ba54a5304ade81e4ffa171ec83c09d4b89c14383692926fc373cae7e75bf3");
            AddReloadModel(outputs, destination, packages[0x52296686f87b0602UL],
                "Assets/tpp/weapon/amo/Scenes/am06_main2_def.fmdl", "d84ce5cdcea29f45433ff0c8c9dc5c72c693c8c7478126bb9bf6e1679bd6373e");
            AddReloadModel(outputs, destination, packages[0x52298f8d95f6b1bbUL],
                "Assets/tpp/weapon/amo/Scenes/am12_main0_def.fmdl", "d030a17847888f6b3e1873861d9049fc174836df4cb9c9d733e1e1e70a33b90e");
            AddReloadModel(outputs, destination, packages[0x52290e905be1c21eUL],
                "Assets/tpp/weapon/amo/Scenes/am13_main0_def.fmdl", "5d226c1220ed504cce6a6fba331b037a136e16ddf59fc69eec529b8be1d3887d");
            AddReloadModel(outputs, destination, packages[0x522b5300c4941280UL],
                "Assets/tpp/weapon/amo/Scenes/am15_main1_def.fmdl", "505e94cb06815c6010fb52f75f41fda76bea5f8498f470c22df1ee306004bf65");
            AddReloadModel(outputs, destination, packages[0x522be56f435016aeUL],
                "Assets/tpp/weapon/hag/Scenes/hg00_ammo0_def.fmdl", "1fde78a1b92ad7c5409660d4b55b1e6f4b4061b6c59bb83e669763d2621e86bf");
            AddReloadModel(outputs, destination, packages[0x52280a6f23b06325UL],
                "Assets/tpp/weapon/hag/Scenes/hg06_ammo0_def.fmdl", "38a657e8e34e7a58fc591ad7b45e9b599457973f41f3229e4a3a680d36427d2f");
            AddReloadModel(outputs, destination, packages[0x522bc7c0484c2944UL],
                "Assets/tpp/weapon/hag/Scenes/hg06_ammo1_def.fmdl", "2904168d1f4d0d544f566f3c11f67c3317d91433a751e99c634fdce87483f448");
        }
        {
            var packages = ReadArchive(Path.Combine(game, "master", "chunk0.dat"),
                0x52282a5f83a94178UL, 0x522926dd001fa89bUL, 0x52293d6b0e1c576dUL, 0x522b86ff5aaec17bUL);
            AddReloadModel(outputs, destination, packages[0x52293d6b0e1c576dUL],
                "Assets/tpp/weapon/amo/Scenes/am04_main0_def.fmdl", "c87d30bf9e3fd7ab55a46f821c8b11ba2f32c3025dedfc1a9cc2840e291b8df3");
            AddReloadModel(outputs, destination, packages[0x522b86ff5aaec17bUL],
                "Assets/tpp/weapon/amo/Scenes/am06_main0_def.fmdl", "d63eb4f9afd38620a30dd2d21b3051f4f2d81fd64b2e91f47a405867adaa2e8b");
            AddReloadModel(outputs, destination, packages[0x522926dd001fa89bUL],
                "Assets/tpp/weapon/mis/Scenes/ms00_ammo0_def.fmdl", "6d7b7dfc8974f881a6a03df1dfd723531258af0f87df18365c27f9b20d6ea7e3");
            AddReloadModel(outputs, destination, packages[0x52282a5f83a94178UL],
                "Assets/tpp/weapon/mis/Scenes/ms02_ammo0_def.fmdl", "f6a08a1964ee15d00e9cbbee074aef3f2b1299d381c4436734ee5ab05c245053");
        }
        {
            var packages = ReadArchive(Path.Combine(game, "master", "chunk1.dat"),
                0x522835a1d9a2d7efUL, 0x52283a28e3b0463fUL, 0x52283f8c79d9d3caUL, 0x52284553e3dc4776UL,
                0x5228b1391faf8ceeUL, 0x5228b2079761c9a2UL, 0x5228c1b4bbf4938bUL, 0x5228de699321b760UL,
                0x5228ef4d9cfd0112UL, 0x5228fcfdc85e88e5UL, 0x522917dff53fbee6UL, 0x5229198e97f23febUL,
                0x5229237fa00b330cUL, 0x52294b3971999da3UL, 0x52294e08eb090394UL, 0x5229903c5077bad5UL,
                0x52299388387fd187UL, 0x5229ae09c58ac42aUL, 0x5229db0d49d4e978UL, 0x5229dced70e937e9UL,
                0x522a09c9c207684fUL, 0x522a130df693e02fUL, 0x522a2655ab986b43UL, 0x522a3f10ee3503c1UL,
                0x522a81bb88bcfca0UL, 0x522a876d082bb304UL, 0x522a9292ea9e2259UL, 0x522a93bab9e14af8UL,
                0x522aa42056eda865UL, 0x522aa63be231849dUL, 0x522ab625c15f12c8UL, 0x522ac7d0d0627c21UL,
                0x522ac7fb9f0e3a52UL, 0x522aca1d56d8cb61UL, 0x522ad7957682ab87UL, 0x522adf33cb7dfc10UL,
                0x522ae4649630262aUL, 0x522af085bbfdb3a7UL, 0x522afd220b5b7e3dUL, 0x522b0672dfd386a6UL,
                0x522b36aea3db5182UL, 0x522b3f7b158941bbUL, 0x522b4f77695ce0beUL, 0x522b5696b5c90309UL,
                0x522b6631a4606a01UL, 0x522b92619e730ce9UL, 0x522bc229c6a4244fUL, 0x522bcd1468b5d8b7UL,
                0x522be2f0f1e88feaUL, 0x522bea2320f07c8fUL);
            AddReloadModel(outputs, destination, packages[0x522b36aea3db5182UL],
                "Assets/tpp/weapon/amo/Scenes/am00_main2_def.fmdl", "dbdb3b41df7cb0ff99b5441f125b12a0e9315151ea823a6f7e943aec485524b8");
            AddReloadModel(outputs, destination, packages[0x522aa42056eda865UL],
                "Assets/tpp/weapon/amo/Scenes/am00_main3_def.fmdl", "a106088d9b7f96b6849e18db24558343d55715660552223d335c4ade3ece7691");
            AddReloadModel(outputs, destination, packages[0x522ad7957682ab87UL],
                "Assets/tpp/weapon/amo/Scenes/am00_main4_def.fmdl", "253fc19287d00aa67607d7d85761be4bb771fb6c154a198eb1970a93560bfa1f");
            AddReloadModel(outputs, destination, packages[0x522a130df693e02fUL],
                "Assets/tpp/weapon/amo/Scenes/am01_main0_def.fmdl", "3bfb261a052d2224a4f8e7d7803bf8daa5ee3bbac09bcfc87d822f8fb030e3a0");
            AddReloadModel(outputs, destination, packages[0x5228fcfdc85e88e5UL],
                "Assets/tpp/weapon/amo/Scenes/am01_main1_def.fmdl", "01d6abc195dfc814f3404893e05f80d2980923567d19441be4485ef56d9924e2");
            AddReloadModel(outputs, destination, packages[0x522835a1d9a2d7efUL],
                "Assets/tpp/weapon/amo/Scenes/am01_main2_def.fmdl", "45441b7e8e2c1498bcbcd1aa781f26c668e821fd5b3d3bb6ee4e20c70ae67e27");
            AddReloadModel(outputs, destination, packages[0x522ac7fb9f0e3a52UL],
                "Assets/tpp/weapon/amo/Scenes/am01_main3_def.fmdl", "c6f673704226217258f3cbb436cfd064c58aef315a5e8a2e4253f966598044f6");
            AddReloadModel(outputs, destination, packages[0x5229db0d49d4e978UL],
                "Assets/tpp/weapon/amo/Scenes/am01_main4_def.fmdl", "7ab41dc9685292466614124cfd0cba6e200e7de2c0dbcc19696c4a5f33a71205");
            AddReloadModel(outputs, destination, packages[0x522aca1d56d8cb61UL],
                "Assets/tpp/weapon/amo/Scenes/am02_main1_def.fmdl", "e06ffd96e7b7412982a6baeb9e04cbbb496fcda1bc40c4f35538383a22865f44");
            AddReloadModel(outputs, destination, packages[0x52299388387fd187UL],
                "Assets/tpp/weapon/amo/Scenes/am02_main2_def.fmdl", "232bcd1110aaf35f90cf569505622de91daa2d35898902f326bea019cb7fe381");
            AddReloadModel(outputs, destination, packages[0x522b3f7b158941bbUL],
                "Assets/tpp/weapon/amo/Scenes/am02_main3_def.fmdl", "02d1c733139ee53797f737b0b7f4b27109211281e6d9cc97b96890aec75bfdf7");
            AddReloadModel(outputs, destination, packages[0x5228de699321b760UL],
                "Assets/tpp/weapon/amo/Scenes/am02_main5_def.fmdl", "32d298deb5a6a659720d339bd365f6ed9c02ce2e21618cd3527896369c310caf");
            AddReloadModel(outputs, destination, packages[0x522a3f10ee3503c1UL],
                "Assets/tpp/weapon/amo/Scenes/am04_main3_def.fmdl", "c25f152f71ba894d683f9e522abfedb1025c52f84bf1e90ede512e056ff7f514");
            AddReloadModel(outputs, destination, packages[0x522adf33cb7dfc10UL],
                "Assets/tpp/weapon/amo/Scenes/am06_main1_def.fmdl", "1c9cd0232fa833e00139a49c5be2adfa0a386e7174bef58d1e556c844cc8cdf3");
            AddReloadModel(outputs, destination, packages[0x522bcd1468b5d8b7UL],
                "Assets/tpp/weapon/amo/Scenes/am07_main0_def.fmdl", "02b648592318762d8da685aa261d54cc1fc88c383943fb822a2021a230b425ab");
            AddReloadModel(outputs, destination, packages[0x52294b3971999da3UL],
                "Assets/tpp/weapon/amo/Scenes/am07_main1_def.fmdl", "d88abc9356e955d8eb4aeac81280be7068f6df8f01e7fc60866f0c3b99955bdb");
            AddReloadModel(outputs, destination, packages[0x522a93bab9e14af8UL],
                "Assets/tpp/weapon/amo/Scenes/am07_main2_def.fmdl", "3c7341e270a5ba6843362c3affc32d40a2be29670a65617c26c582184c4a3813");
            AddReloadModel(outputs, destination, packages[0x522bc229c6a4244fUL],
                "Assets/tpp/weapon/amo/Scenes/am08_main0_def.fmdl", "b7043595b49fac5b53ca2e74a5f5745dbb0e1e41e5d2cdb2736c273dc350c17b");
            AddReloadModel(outputs, destination, packages[0x522917dff53fbee6UL],
                "Assets/tpp/weapon/amo/Scenes/am08_main1_def.fmdl", "5b41dcc8afab2f2289423d6c72679346fe25b9cfd2657add6a55aa29cd29f1f2");
            AddReloadModel(outputs, destination, packages[0x522a81bb88bcfca0UL],
                "Assets/tpp/weapon/amo/Scenes/am08_main2_def.fmdl", "4f6abcba0d5c309c4b6e93d0cc25d6371482b4219bf638813a4510cb5cd7a8fa");
            AddReloadModel(outputs, destination, packages[0x522a9292ea9e2259UL],
                "Assets/tpp/weapon/amo/Scenes/am09_main0_def.fmdl", "21d110782e98fec30d1c9530206e700ead0deec7da647d1ef6922cc192e422d1");
            AddReloadModel(outputs, destination, packages[0x522b4f77695ce0beUL],
                "Assets/tpp/weapon/amo/Scenes/am09_main2_def.fmdl", "0af288bedd9f4e86a69bcdd5c43405bfcbeff32acc399bcd3d096b12b69d43b9");
            AddReloadModel(outputs, destination, packages[0x522ac7d0d0627c21UL],
                "Assets/tpp/weapon/amo/Scenes/am10_main0_def.fmdl", "f75eadf0e5a5378ac91e483e09e964d8aee0fb25d7d75eb358bef90d5206a5ea");
            AddReloadModel(outputs, destination, packages[0x5228c1b4bbf4938bUL],
                "Assets/tpp/weapon/amo/Scenes/am10_main1_def.fmdl", "1cb180b9940108a9bf3d5a405209b2accc3c05d2ec8ea23e2303c167c4aab9c8");
            AddReloadModel(outputs, destination, packages[0x522a09c9c207684fUL],
                "Assets/tpp/weapon/amo/Scenes/am10_main2_def.fmdl", "3cee06f7efed05301c6e437ca110546b96612da4a07880a4521f1dd0f6006daa");
            AddReloadModel(outputs, destination, packages[0x52283f8c79d9d3caUL],
                "Assets/tpp/weapon/amo/Scenes/am10_main3_def.fmdl", "cae03fa0d459bed3706de1c8d7f2d5e79222c558105bb26ff398987536832bca");
            AddReloadModel(outputs, destination, packages[0x52283a28e3b0463fUL],
                "Assets/tpp/weapon/amo/Scenes/am13_main1_def.fmdl", "d7e98660224b3c794135cd7cdea47988259dea515b0a696024f6b15e4b0295b2");
            AddReloadModel(outputs, destination, packages[0x5229237fa00b330cUL],
                "Assets/tpp/weapon/amo/Scenes/am14_main0_def.fmdl", "2f1b691bf47c9cbb9d32783e3390d6548b69ad27b094bfe8d45bea6371265e37");
            AddReloadModel(outputs, destination, packages[0x5229dced70e937e9UL],
                "Assets/tpp/weapon/amo/Scenes/am15_main0_def.fmdl", "6ff2fe6bd0694b2e016b18c4d98723ade4ba5b9457b2aeb2d0131af5296f8b4c");
            AddReloadModel(outputs, destination, packages[0x5229198e97f23febUL],
                "Assets/tpp/weapon/amo/Scenes/am15_main2_def.fmdl", "69b1d53a99e426235bac0b7662be5b41dcc0251f52147e21a9abb71d6f18bc82");
            AddReloadModel(outputs, destination, packages[0x5229ae09c58ac42aUL],
                "Assets/tpp/weapon/amo/Scenes/am16_main0_def.fmdl", "ed5fa4349c4fe4b7f16474d58fdd34e0f08f955a1eccf6612e6d08c113afb9cd");
            AddReloadModel(outputs, destination, packages[0x522aa63be231849dUL],
                "Assets/tpp/weapon/amo/Scenes/am16_main1_def.fmdl", "307a0cf81b729cd660a3a8e6200e9b24768ee67a97cefdabb207945c89dec4e7");
            AddReloadModel(outputs, destination, packages[0x5228ef4d9cfd0112UL],
                "Assets/tpp/weapon/amo/Scenes/am16_main2_def.fmdl", "8d51a1fd5d34257409f57a9db6d8b140045406bef78311aff6fdf5dd2c357dac");
            AddReloadModel(outputs, destination, packages[0x522bea2320f07c8fUL],
                "Assets/tpp/weapon/amo/Scenes/am16_main3_def.fmdl", "ea43efc64adcf1709963cfdeca59652c15af3fd3f88dba052248a6878a3bc06b");
            AddReloadModel(outputs, destination, packages[0x522af085bbfdb3a7UL],
                "Assets/tpp/weapon/grl/Scenes/gl02_ammo0_def.fmdl", "dd53d248c8ab2eff6d90c1d05db02ac86c874032942fd05dac83b587f9dce5f2");
            AddReloadModel(outputs, destination, packages[0x522ae4649630262aUL],
                "Assets/tpp/weapon/grl/Scenes/gl02_ammo1_def.fmdl", "aa14854d92da7e5c5f22ecf5a03bab6bb51ac07869613c0fe0bfa4c50fe318fb");
            AddReloadModel(outputs, destination, packages[0x522b5696b5c90309UL],
                "Assets/tpp/weapon/grl/Scenes/gl02_ammo2_def.fmdl", "ad2f7451f50181778bc855471d74bbc4a8051f443df8457e83ca38084e429edc");
            AddReloadModel(outputs, destination, packages[0x522a2655ab986b43UL],
                "Assets/tpp/weapon/hag/Scenes/hg00_ammo1_def.fmdl", "09f65bb88c5a1a80f2fc341bdbfdbe017d3c245e273e7389375040555e56ac50");
            AddReloadModel(outputs, destination, packages[0x5228b2079761c9a2UL],
                "Assets/tpp/weapon/hag/Scenes/hg01_ammo0_def.fmdl", "a2d9c267b40bd5c26012ec99ebf55612a72666812d6d7a942234862353bc6799");
            AddReloadModel(outputs, destination, packages[0x5228b2079761c9a2UL],
                "Assets/tpp/weapon/hag/Scenes/hg01_ammo1_def.fmdl", "eede7a30e0f625f67a8e4b3140b0cc166f8608c836f9d11fadf56e06c06438e8");
            AddReloadModel(outputs, destination, packages[0x522b92619e730ce9UL],
                "Assets/tpp/weapon/hag/Scenes/hg08_ammo0_def.fmdl", "29510ef0a530c32848873256e5e94cfab876ecccac0460bddd00946cdae091b5");
            AddReloadModel(outputs, destination, packages[0x522a876d082bb304UL],
                "Assets/tpp/weapon/hag/Scenes/hg08_ammo1_def.fmdl", "9dc388429f1c5d342343a184fd758dfad36bb9ea2d95514c1fb3a6f504e98118");
            AddReloadModel(outputs, destination, packages[0x522be2f0f1e88feaUL],
                "Assets/tpp/weapon/hag/Scenes/hg09_ammo0_def.fmdl", "570cba74328c5d643f8b7adc89970a5341842d783bc08d28fd8ae08e0652c709");
            AddReloadModel(outputs, destination, packages[0x522b0672dfd386a6UL],
                "Assets/tpp/weapon/hag/Scenes/hg09_ammo1_def.fmdl", "e2a096202665d940f232a102e6a29b9f8d7966d7e5adb589460389bbe9b9efee");
            AddReloadModel(outputs, destination, packages[0x5228b2079761c9a2UL],
                "Assets/tpp/weapon/hag/Scenes/hg10_ammo0_def.fmdl", "52453d9cbfaf411ee39b09dd3cd6f657d923a9f9da31d7f672e530bf953be080");
            AddReloadModel(outputs, destination, packages[0x5229903c5077bad5UL],
                "Assets/tpp/weapon/hag/Scenes/hg10_ammo1_def.fmdl", "9bd49d4c36d0e58f13237f9842369471853bfdf75da72935f9dfb6b67d3d8c50");
            AddReloadModel(outputs, destination, packages[0x522ab625c15f12c8UL],
                "Assets/tpp/weapon/hag/Scenes/hg10_ammo2_def.fmdl", "6a23a6089e3e2eec4a79e62d9e5b92ae3c5c7e0de7eff9445e8b3b6758e23089");
            AddReloadModel(outputs, destination, packages[0x522b6631a4606a01UL],
                "Assets/tpp/weapon/mis/Scenes/ms00_ammo1_def.fmdl", "37a339592de6abaee98d038a8c1f94279029149f56cbc15251e3ba58afaa595d");
            AddReloadModel(outputs, destination, packages[0x5228b1391faf8ceeUL],
                "Assets/tpp/weapon/mis/Scenes/ms00_ammo2_def.fmdl", "16c88be05e9a4c1f5c87fc99421a94b5dbacc1be8b615b2868ab436c862cfe39");
            AddReloadModel(outputs, destination, packages[0x522afd220b5b7e3dUL],
                "Assets/tpp/weapon/mis/Scenes/ms01_ammo0_def.fmdl", "d626be43ae49a0592a2c36aa6ce8948722c438f459fc10996fd117961d301599");
            AddReloadModel(outputs, destination, packages[0x52294e08eb090394UL],
                "Assets/tpp/weapon/mis/Scenes/ms02_ammo1_def.fmdl", "2c96b4711707cd0a5d406541831d126e1732762eb04a5721fac8a020934dc933");
            AddReloadModel(outputs, destination, packages[0x52284553e3dc4776UL],
                "Assets/tpp/weapon/mis/Scenes/ms03_ammo0_def.fmdl", "b80e309bc0754cd92e31a79533dceb211e8a1930cb53e421c17bacaed001ec5d");
        }
    }

    static void AddReloadModel(Dictionary<string, byte[]> outputs, string destination, byte[] package, string path, string digest)
    {
        outputs.Add(SafeTarget(destination, path), ReadModel(package, new ModelSpec(path, digest)));
    }

    static void ImportReloadTextures(string game, string destination, Dictionary<string, byte[]> outputs)
    {
        // Bundled FTEX headers and their first mip stream live in the
        // variant package. Higher mips may come from another archive.
        var textures = new Dictionary<ulong, byte[]>();
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "1/MGSVTUPDATEV0110/0/01.dat"),
            0xb5709559e27e0830UL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "chunk1.dat"),
            0xb2f835a1d9a2d7efUL, 0xb2f83a28e3b0463fUL, 0xb2f83f8c79d9d3caUL, 0xb2f84553e3dc4776UL,
            0xb2f852cba5f4c278UL, 0xb2f86f3665c69e03UL, 0xb2f8b1391faf8ceeUL, 0xb2f8c1b4bbf4938bUL,
            0xb2f8de699321b760UL, 0xb2f8fcfdc85e88e5UL, 0xb2f917dff53fbee6UL, 0xb2f9198e97f23febUL,
            0xb2f91a9082859d30UL, 0xb2f9237fa00b330cUL, 0xb2f94b3971999da3UL, 0xb2f94e08eb090394UL,
            0xb2f950f060a68f66UL, 0xb2f99388387fd187UL, 0xb2f9a78d1f031782UL, 0xb2f9ae09c58ac42aUL,
            0xb2f9db0d49d4e978UL, 0xb2f9dced70e937e9UL, 0xb2fa09c9c207684fUL, 0xb2fa130df693e02fUL,
            0xb2fa2655ab986b43UL, 0xb2fa2899f5dddbb9UL, 0xb2fa81bb88bcfca0UL, 0xb2fa876d082bb304UL,
            0xb2fa9292ea9e2259UL, 0xb2fa93bab9e14af8UL, 0xb2faa42056eda865UL, 0xb2fab625c15f12c8UL,
            0xb2fac7d0d0627c21UL, 0xb2fac7fb9f0e3a52UL, 0xb2faca1d56d8cb61UL, 0xb2fad10a047ac6ebUL,
            0xb2fad7957682ab87UL, 0xb2fadf33cb7dfc10UL, 0xb2fae353c1cdcc05UL, 0xb2fae4649630262aUL,
            0xb2faecd6990183efUL, 0xb2faf085bbfdb3a7UL, 0xb2fafd220b5b7e3dUL, 0xb2fb0672dfd386a6UL,
            0xb2fb1ccc16c014ddUL, 0xb2fb36aea3db5182UL, 0xb2fb3ebfec580e26UL, 0xb2fb3f7b158941bbUL,
            0xb2fb4aa8ead859c0UL, 0xb2fb4f77695ce0beUL, 0xb2fb5696b5c90309UL, 0xb2fb6631a4606a01UL,
            0xb2fb92619e730ce9UL, 0xb2fbb2ef926bf91eUL, 0xb2fbb36fd3a1437dUL, 0xb2fbbb3b8c7b83a9UL,
            0xb2fbc229c6a4244fUL, 0xb2fbcd1468b5d8b7UL, 0xb2fbe2f0f1e88feaUL, 0xb2fbe908447f8a5fUL,
            0xb2fbeaeea9dcf262UL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture0.dat"),
            0x571802f8e6340e20UL, 0x57183411d370a787UL, 0x57187f67e5be3016UL, 0x57189d40d5f6931eUL,
            0x5718b505753f12adUL, 0x5718b95a93cf859bUL, 0x5718ca5112532e53UL, 0x5718f3f65ba4f32aUL,
            0x5718faba47e3a6c9UL, 0x5718fb0ca82c4330UL, 0x5719295ab45b873dUL, 0x5719619c0476b658UL,
            0x571965896f6b8119UL, 0x571997318c17e133UL, 0x571997bb624034f1UL, 0x5719bc35dbdbed05UL,
            0x5719c7fe95155f3dUL, 0x5719e55c0f53b966UL, 0x5719fb51ffb97dddUL, 0x571a2e61b42a5223UL,
            0x571a3c265ce99573UL, 0x571a3de4be47b787UL, 0x571a768dd8af2bd0UL, 0x571a805283f0078bUL,
            0x571a8547812b34a2UL, 0x571b21c9b54e36b1UL, 0x571b348a0614b844UL, 0x571b680d32c31680UL,
            0x571b78bd3dc4226aUL, 0x571b86065acdf165UL, 0x571bc337cd9a3793UL, 0x571bd4c8ebffec20UL,
            0x571bdc0fa3dc97ccUL, 0x571bf62eefa6fbc1UL, 0xb57002f8e6340e20UL, 0xb570282f530aaba2UL,
            0xb5703411d370a787UL, 0xb5704758041b2263UL, 0xb5706d78d346ab3aUL, 0xb5707f67e5be3016UL,
            0xb5709d40d5f6931eUL, 0xb570b505753f12adUL, 0xb570b6eeb0414b0eUL, 0xb570b95a93cf859bUL,
            0xb570ca5112532e53UL, 0xb570f3f65ba4f32aUL, 0xb570faba47e3a6c9UL, 0xb570fb0ca82c4330UL,
            0xb57127ec8c789032UL, 0xb571295ab45b873dUL, 0xb571619c0476b658UL, 0xb57165896f6b8119UL,
            0xb571743af915d191UL, 0xb57197318c17e133UL, 0xb57197bb624034f1UL, 0xb571bc35dbdbed05UL,
            0xb571c7fe95155f3dUL, 0xb571caacbc34a4e4UL, 0xb571e55c0f53b966UL, 0xb571f313421c1338UL,
            0xb571fb51ffb97dddUL, 0xb5722e61b42a5223UL, 0xb5723a4219414cedUL, 0xb5723c265ce99573UL,
            0xb5723de4be47b787UL, 0xb5723f24e29483e5UL, 0xb572768dd8af2bd0UL, 0xb572805283f0078bUL,
            0xb57284a16410718aUL, 0xb5728547812b34a2UL, 0xb572d04d745992d5UL, 0xb57311d43725b7dcUL,
            0xb57321c9b54e36b1UL, 0xb57331e75ab27389UL, 0xb573348a0614b844UL, 0xb5736481988d75f5UL,
            0xb573680d32c31680UL, 0xb57378bd3dc4226aUL, 0xb57386065acdf165UL, 0xb573c337cd9a3793UL,
            0xb573d4c8ebffec20UL, 0xb573dc0fa3dc97ccUL, 0xb573f3626503e8aaUL, 0xb573f406bc93d5afUL,
            0xb573f62eefa6fbc1UL, 0xb573f8d4571b5eceUL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture2.dat"),
            0x57197274c65680daUL, 0xb57093af49a4701aUL, 0xb5717274c65680daUL, 0xb573cb5fc5a6e14dUL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture3.dat"),
            0x5718456d013e13e0UL, 0xb570456d013e13e0UL, 0xb570ce241b47b579UL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture4.dat"),
            0x571b394e002c9fc5UL, 0xb570dec70b42ce86UL, 0xb573394e002c9fc5UL)) textures.Add(entry.Key, entry.Value);
        AddReloadTexture(outputs, destination, textures, 0xb2f91a9082859d30UL,
            "3b10970e50e8befc7196a9dfcd7cbcf0fc21a139c20dd44ac264badd99f6f173", 96, 192, 288, 7248,
            "Assets/tpp/weapon/amo/Pictures/am00_main1_def_c00_bsm.dds",
            "5573017c3875b0476b736674d256e9b4220dc1684cecec2cde4ff87a4fd85f46", 0x1569295ab45b873dUL, 0xb571295ab45b873dUL, 0x5719295ab45b873dUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb36aea3db5182UL,
            "ffaeef0456d683e4b31b5aca13f26d8ce0af7a80db8ba297d9c17f608a76b171", 96, 176, 272, 8208,
            "Assets/tpp/weapon/amo/Pictures/am00_main2_def_c00_bsm.dds",
            "4eda3161cbd8f195342849399afc4b408ccfd44d071dc149c08a2f5203611ec2", 0x156ad04d745992d5UL, 0xb572d04d745992d5UL);
        AddReloadTexture(outputs, destination, textures, 0xb2faa42056eda865UL,
            "e2b88ae72b63f8105bc836c51ea0012ef02812e859f6f0c55d1baaa0700a3899", 1968, 192, 2160, 8304,
            "Assets/tpp/weapon/amo/Pictures/am00_main3_def_c00_bsm.dds",
            "76848d4155c1f47d754c92f1d4d51150855a443f5aecbbe4b20beba6ca662be8", 0x156a768dd8af2bd0UL, 0xb572768dd8af2bd0UL, 0x571a768dd8af2bd0UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fad7957682ab87UL,
            "c3f7dc301d31a8a760b22185f5c9810d314cd6f0c62ea6c1729bd680a1cae51f", 11200, 176, 11376, 7760,
            "Assets/tpp/weapon/amo/Pictures/am00_main4_def_c00_bsm.dds",
            "3b8c27035054727073734d9b3d3c47675623fc0c80d22dc5cacfc1eb0c733e78", 0x156a3a4219414cedUL, 0xb5723a4219414cedUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa130df693e02fUL,
            "4be665f6e3b16dcee76c3e981c47874d7affbb2c028c997c87fd9aa465108392", 18880, 192, 19072, 8256,
            "Assets/tpp/weapon/amo/Pictures/am01_main0_def_c00_bsm.dds",
            "13790aaa13661af7fba9bad5e679b537d74e7be3d638af777f929b5dcf0acb87", 0x156b394e002c9fc5UL, 0xb573394e002c9fc5UL, 0x571b394e002c9fc5UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8fcfdc85e88e5UL,
            "df6bbe7b4c1891fff33ad4ac2295bbc53b6591b7034fb581dfc57b587a70e0ec", 96, 192, 288, 8272,
            "Assets/tpp/weapon/amo/Pictures/am01_main1_def_c00_bsm.dds",
            "00d5490140f9e3d1238f8958a71cdcb8ea996cf31827f3291816e0de0ce6933a", 0x156a3de4be47b787UL, 0xb5723de4be47b787UL, 0x571a3de4be47b787UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f835a1d9a2d7efUL,
            "13dff373765caeecd3e50d23d5f5163296fa4f132aa2465faf382c71507ac969", 4704, 176, 4880, 8064,
            "Assets/tpp/weapon/amo/Pictures/am01_main2_def_c00_bsm.dds",
            "b955f78c2e91937dfbbb4bb681217943ddeeb3a978bb6f42204f841e015cd137", 0x156bf406bc93d5afUL, 0xb573f406bc93d5afUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fac7fb9f0e3a52UL,
            "f7a3d86bbd15913d3e01569f22102498c5eca8feaa810567c67c6fa8faab912d", 15552, 192, 15744, 8480,
            "Assets/tpp/weapon/amo/Pictures/am01_main3_def_c00_bsm.dds",
            "11155c9c70da9561eea7a93b17ba5b566171f5b1658af41cae277301a9ccbeb3", 0x1569fb51ffb97dddUL, 0xb571fb51ffb97dddUL, 0x5719fb51ffb97dddUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9db0d49d4e978UL,
            "5c7be2ce7637214d3fac75b2e04812966365e175f63a94f5ffdb1807e9cf4b81", 96, 192, 288, 4528,
            "Assets/tpp/weapon/amo/Pictures/am01_main4_def_c00_bsm.dds",
            "9e2d2b5f759ebb0cf5161bb90e66471b1d1a8654c9e9ab1e5e7929957bbbb937", 0x156a805283f0078bUL, 0xb572805283f0078bUL, 0x571a805283f0078bUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbeaeea9dcf262UL,
            "a21f2c3413bc31c83929f8cd954cfc42b59c9d819e828131d2f4e4369912a77a", 96, 176, 272, 7312,
            "Assets/tpp/weapon/amo/Pictures/am02_main0_def_c00_bsm.dds",
            "fcb753e77b8b1ccf4e417e47bffa759c469bb069320d3293b87908ce9d2ac4c6", 0x156893af49a4701aUL, 0xb57093af49a4701aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2faca1d56d8cb61UL,
            "cbcbe99f34a6356092b6496ff6b6ace3ee3d9af237f67e0485a78cac5ed41398", 96, 176, 272, 8256,
            "Assets/tpp/weapon/amo/Pictures/am02_main1_def_c00_bsm.dds",
            "b80665dc88144b492aa8ce7b7d9ae212e013d5b5383131a71a0042c83318d508", 0x1568b6eeb0414b0eUL, 0xb570b6eeb0414b0eUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f99388387fd187UL,
            "43ed690d306cb5ee93ad94eade61289f44b37814efb05b1dffe58a64fab53208", 96, 176, 272, 8144,
            "Assets/tpp/weapon/amo/Pictures/am02_main2_def_c00_bsm.dds",
            "428595c16963e90622f4a1e426ec0e63e5f541271fcf198114b9bcb4b596cd96", 0x156a84a16410718aUL, 0xb57284a16410718aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb3f7b158941bbUL,
            "60a976766f99a250d54f13bd27da3675f90b05450a6945d04e45e6c7dec494e3", 96, 192, 288, 7408,
            "Assets/tpp/weapon/amo/Pictures/am02_main3_def_c00_bsm.dds",
            "1edc4339e9f3126630e660805806fd9e8b388da6d5036f1742ec567c9f8744f2", 0x1569c7fe95155f3dUL, 0xb571c7fe95155f3dUL, 0x5719c7fe95155f3dUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f86f3665c69e03UL,
            "2fdb52dabd2fccd1c0949edcea8024339dcdbe4ec3136eb90d74495dd7520343", 10016, 176, 10192, 8176,
            "Assets/tpp/weapon/amo/Pictures/am02_main4_def_c00_bsm.dds",
            "21dd4b8ec901dfa83c431bf3acb14b2ae73b0b5a0942fdf5646f6b855e7015d4", 0x156bf8d4571b5eceUL, 0xb573f8d4571b5eceUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb3ebfec580e26UL,
            "046a5af447370a4faaf093202adb225493cfc6c75e62db3cc507005d560677e1", 96, 176, 272, 6960,
            "Assets/tpp/weapon/amo/Pictures/am04_main0_def_c00_bsm.dds",
            "28e9f7e8c345e9690880547318f48e73984d13a343f3486f56440a43aef3c3c4", 0x15686d78d346ab3aUL, 0xb5706d78d346ab3aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fae353c1cdcc05UL,
            "409c43c2934caa43be71c597e7597d7c53168e118da20780fdedac339b0344d7", 96, 192, 288, 6544,
            "Assets/tpp/weapon/amo/Pictures/am04_main1_def_c00_bsm.dds",
            "b18f8f8b0a77ea61ec80cf38b06e5345203b8e9bcd1862fb694339780902529c", 0x15689559e27e0830UL, 0xb5709559e27e0830UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fad10a047ac6ebUL,
            "1599004690078c2f108ca7b562db6ebe7313d3859eac0567dc9df897008ce2a9", 15856, 176, 16032, 7984,
            "Assets/tpp/weapon/amo/Pictures/am05_main0_def_c00_bsm.dds",
            "e999dde20aca40af412bc5930186bbbb41485b4870473665c09f24411a7efab7", 0x156b11d43725b7dcUL, 0xb57311d43725b7dcUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f950f060a68f66UL,
            "8205032efeb4c3dd10e6ca6f3894defda4a236654a28f5f5c27be65cfcd4762d", 96, 192, 288, 8384,
            "Assets/tpp/weapon/amo/Pictures/am06_main0_def_c00_bsm.dds",
            "b4ad3ba145781bfad5662fdc8eb01f062bcad88a835ceebc60b38d4a32e8e7e4", 0x15683411d370a787UL, 0xb5703411d370a787UL, 0x57183411d370a787UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fadf33cb7dfc10UL,
            "4bb20c64af28607566fc50431ef9af8c1f987ccf014e2071f630e0c4282ab705", 96, 192, 288, 7824,
            "Assets/tpp/weapon/amo/Pictures/am06_main1_def_c00_bsm.dds",
            "7ebb0fcaf9ca77739901b342ff270abda7876914a3d51483d098c34640e4085e", 0x156b78bd3dc4226aUL, 0xb57378bd3dc4226aUL, 0x571b78bd3dc4226aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f852cba5f4c278UL,
            "83703161acfde91e131115ad497a2a1badd3a45ce9e41db68d068ecbf353f4e2", 96, 192, 288, 6720,
            "Assets/tpp/weapon/amo/Pictures/am06_main2_def_c00_bsm.dds",
            "1c3d76f54be5252695ac30c212225994df1821b53680d2ca9ed9fea187c3753e", 0x15687f67e5be3016UL, 0xb5707f67e5be3016UL, 0x57187f67e5be3016UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbcd1468b5d8b7UL,
            "d509c5a684f9f5a67d9ba92551a817066029faa81e26d4e40607bd217047df9e", 96, 192, 288, 7664,
            "Assets/tpp/weapon/amo/Pictures/am07_main0_def_c00_bsm.dds",
            "039c1be74f216c6105c723cfbe2e3ff4323a20e76d3e98bc67da3f91f63ebf35", 0x1568f3f65ba4f32aUL, 0xb570f3f65ba4f32aUL, 0x5718f3f65ba4f32aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f94b3971999da3UL,
            "bacc7b1e7ca4da5881f0d41ffa8c631cf376078776c6c00b9ca0e49220731e00", 96, 192, 288, 9008,
            "Assets/tpp/weapon/amo/Pictures/am07_main1_def_c00_bsm.dds",
            "a703f2b44e281e7808cbe698915f8f74d06e5daec124a6704863d4bb9e760a27", 0x156bf62eefa6fbc1UL, 0xb573f62eefa6fbc1UL, 0x571bf62eefa6fbc1UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa93bab9e14af8UL,
            "3f7f8b737c60e3c10812886008f8547db63aabd79d901d884a435e1c919d0937", 96, 192, 288, 8672,
            "Assets/tpp/weapon/amo/Pictures/am07_main2_def_c00_bsm.dds",
            "62a14562345b620268ba5a42bd8319970c3dd8cd21fa55b0d3a4273750450132", 0x156bdc0fa3dc97ccUL, 0xb573dc0fa3dc97ccUL, 0x571bdc0fa3dc97ccUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbc229c6a4244fUL,
            "6f0ce9b3bcd0da1b2eb8098225ba913bf94bf6d5e883ce17fc290368a3b77082", 12528, 192, 12720, 8224,
            "Assets/tpp/weapon/amo/Pictures/am08_main0_def_c00_bsm.dds",
            "c9a3d1232bcbb3bdae74f0069dabb18954be6dce1f686e86bfba47b93e7cf371", 0x156802f8e6340e20UL, 0xb57002f8e6340e20UL, 0x571802f8e6340e20UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f917dff53fbee6UL,
            "1659172f72d88ccd2bc328b34988fbb3f7caa4620c9aadf0f12819d1d34a4ab6", 96, 192, 288, 8752,
            "Assets/tpp/weapon/amo/Pictures/am08_main1_def_c00_bsm.dds",
            "88b93e89002d0694cc5fcb23f841618b1f5cf2ec290b7c2dea5bd3a8c229323c", 0x1569bc35dbdbed05UL, 0xb571bc35dbdbed05UL, 0x5719bc35dbdbed05UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa81bb88bcfca0UL,
            "8af240d2b9e8a4472e7ed130b936647d20d33404d9d568d9ff44e51c9eaaaf3f", 96, 192, 288, 8096,
            "Assets/tpp/weapon/amo/Pictures/am08_main2_def_c00_bsm.dds",
            "6de40462256dbd5b3080e94a34d88e39fa032e26212911a6e9b58d83f87c57a0", 0x15697274c65680daUL, 0xb5717274c65680daUL, 0x57197274c65680daUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa9292ea9e2259UL,
            "77ebed4f366cc8867d7a8ff3772d883f6df8dbd6cdb6863edd4513f7f78264a4", 96, 176, 272, 7408,
            "Assets/tpp/weapon/amo/Pictures/am09_main0_def_c00_bsm.dds",
            "01176119c65b7f7bca1ee751e69e2d1aa90029420d649d3a4fe18f7d40602d8a", 0x1568dec70b42ce86UL, 0xb570dec70b42ce86UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb4f77695ce0beUL,
            "230d6863e781408da5884952207e1422b5c1a8a2f4f2c88c891a613c96db405e", 96, 176, 272, 5824,
            "Assets/tpp/weapon/amo/Pictures/am09_main2_def_c00_bsm.dds",
            "72658d4ed851b98762c4708e4f296542588d7e74a38b8640f5ec642cd6033c87", 0x15684758041b2263UL, 0xb5704758041b2263UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fac7d0d0627c21UL,
            "ce61b0ae1715e5b148d677ad961de11594701bec4a8d68108b4164eb3c1f5bf2", 96, 176, 272, 8224,
            "Assets/tpp/weapon/amo/Pictures/am10_main0_def_c00_bsm.dds",
            "9c5a18da2eef889721f8b78c2e7a4b13b46ce3dfc16692cc8c25a6afd5c1dc7b", 0x156bcb5fc5a6e14dUL, 0xb573cb5fc5a6e14dUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8c1b4bbf4938bUL,
            "5e803ab1ec640c0b2d2b119b9e412e9df1d97f3c971ea4e928a59d24b2c22522", 96, 192, 288, 8272,
            "Assets/tpp/weapon/amo/Pictures/am10_main1_def_c00_bsm.dds",
            "3a660f2f28a3fd5f286409255c4222c3f4ecad92d5991b406e838c2d1133f0ef", 0x156b86065acdf165UL, 0xb57386065acdf165UL, 0x571b86065acdf165UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa09c9c207684fUL,
            "54d49c542754842cee6ba346b3f16112e97e2e4933a6185fc0c6d67e89dbff63", 7104, 176, 7280, 6992,
            "Assets/tpp/weapon/amo/Pictures/am10_main2_def_c00_bsm.dds",
            "3c09c250e072cbc2d818fcdc029a42e72aba2a92f91765d1f46949637847a5b4", 0x1569f313421c1338UL, 0xb571f313421c1338UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f83f8c79d9d3caUL,
            "6e6b2646467ea2bf579ab5c83221794722e60d8a87fdeffaad8f5306ceeaa6f7", 96, 192, 288, 4560,
            "Assets/tpp/weapon/amo/Pictures/am10_main3_def_c00_bsm.dds",
            "d7dd02443b08fe0146506bfe7b8e605ed395f3327384fc6736fbd220d6e5d4a6", 0x1568faba47e3a6c9UL, 0xb570faba47e3a6c9UL, 0x5718faba47e3a6c9UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8de699321b760UL,
            "acb449c7be41a366dfefc90ad9bc10664ee8534e3ae871ca7ec5f267371935af", 43760, 160, 43920, 7984,
            "Assets/tpp/weapon/amo/Pictures/am12_main0_def_c00_bsm.dds",
            "e3fa7c5c2f3448fc9d02a7364169d08fff079052e63395633b2d5e70023e5fbe", 0x1568faeaf45a008cUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa2899f5dddbb9UL,
            "8bd31f3f13e05efbe88a68b3ad23e60bcfa9056c88c19162e0dbc98dd0d7f6e5", 96, 192, 288, 6720,
            "Assets/tpp/weapon/amo/Pictures/am13_main0_def_c00_bsm.dds",
            "29720c076e3f6a2aba695423d24e4b1031b16753ebf091f252775ebc26244c0a", 0x156a8547812b34a2UL, 0xb5728547812b34a2UL, 0x571a8547812b34a2UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f83a28e3b0463fUL,
            "7cdaf46feaa6acd3bc1367e03c2541f05808bb25f1019e62a120463fe52fd093", 96, 192, 288, 7104,
            "Assets/tpp/weapon/amo/Pictures/am13_main1_def_c00_bsm.dds",
            "05349b1e11aaad203790cfc4a5c831aaa19b7597c2f4af2a1d05263e0237cd2c", 0x156bd4c8ebffec20UL, 0xb573d4c8ebffec20UL, 0x571bd4c8ebffec20UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9237fa00b330cUL,
            "7ce6b8d3826275e1bfd697d747d1fe78197bbb6cff3bd4663d312281ed05bb9b", 17520, 176, 17696, 4832,
            "Assets/tpp/weapon/amo/Pictures/am14_main0_def_c00_bsm.dds",
            "e7610053ad3b4647e3d118699974908f1ab7dd886609c08aa67033ff57f4aa43", 0x1568282f530aaba2UL, 0xb570282f530aaba2UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9dced70e937e9UL,
            "1642b7a8182f58268035cd9a016bb071380896b3558cfec3a16e28c073aa5a95", 7888, 176, 8064, 7712,
            "Assets/tpp/weapon/amo/Pictures/am15_main0_def_c00_bsm.dds",
            "9649c0407b8d05b62281a068ec2e595e6b8b445393f2d1113478a5a6d06c73dd", 0x1569caacbc34a4e4UL, 0xb571caacbc34a4e4UL);
        AddReloadTexture(outputs, destination, textures, 0xb2faecd6990183efUL,
            "07f3af266b4da313a3f960cadd208b8562060683e8a592548c955cc9afa8544f", 96, 192, 288, 7680,
            "Assets/tpp/weapon/amo/Pictures/am15_main1_def_c00_bsm.dds",
            "26b811dcd84a607762a3d6c233a4de62db6a5967ee74b9ceec8f3393aa2dbf06", 0x156965896f6b8119UL, 0xb57165896f6b8119UL, 0x571965896f6b8119UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9198e97f23febUL,
            "6396ce96d1a6a1baa43d8c192581e47f7a2629f2e1aec3116fb30da285e73f99", 96, 192, 288, 4336,
            "Assets/tpp/weapon/amo/Pictures/am15_main2_def_c00_bsm.dds",
            "a68fc7d5c4855ede3b9b567405feb03ec289de46e239942d2002953220cd8883", 0x156b680d32c31680UL, 0xb573680d32c31680UL, 0x571b680d32c31680UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9ae09c58ac42aUL,
            "7c261bd1652c49b810bc39f824b0fc0b35d88d820667595be9ae684e6edca9b4", 4368, 192, 4560, 3072,
            "Assets/tpp/weapon/amo/Pictures/am16_main0_def_c00_bsm.dds",
            "326c4c93b73e0bae5a5e4c6568e6a36305b862a8d7801eceb82ea71c0ff27ed5", 0x1569e55c0f53b966UL, 0xb571e55c0f53b966UL, 0x5719e55c0f53b966UL);
        AddReloadTexture(outputs, destination, textures, 0xb2faf085bbfdb3a7UL,
            "2ac938556819b96b38e3871b4e120001b7c6b213f6c289dc4e61c740a36229ad", 28912, 192, 29104, 7184,
            "Assets/tpp/weapon/grl/Pictures/gl02_ammo0_def_c00_bsm.dds",
            "0462d55c4707f03d83ba6c89cdad6218412c76300570ef23fe04f64642375e21", 0x1569619c0476b658UL, 0xb571619c0476b658UL, 0x5719619c0476b658UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fae4649630262aUL,
            "99f2c0a0ff9718c98220a556d1f5d23ff618681c29fab416afa4a8d44f2331ac", 31488, 176, 31664, 6608,
            "Assets/tpp/weapon/grl/Pictures/gl02_ammo1_def_c00_bsm.dds",
            "d3fcb8221e2e48ed2f4167ef8ce900ab3a23796b3ba504f23bed6bdfe535e8de", 0x156a3f24e29483e5UL, 0xb5723f24e29483e5UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb5696b5c90309UL,
            "7e09923f6cd9fb8d8681021f4b6ac86fda14516b28d0fcf113e70109c7eb13d7", 28912, 192, 29104, 5712,
            "Assets/tpp/weapon/grl/Pictures/gl02_ammo2_def_c00_bsm.dds",
            "a25fae2fd08e3b35900517e60e701ce4734d16065461417227e347570eb24dbd", 0x156b348a0614b844UL, 0xb573348a0614b844UL, 0x571b348a0614b844UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbe908447f8a5fUL,
            "8c497a3b5693134c3137725e4e043ccca9db37dd177e34f9b1a9ee984dd247dd", 8176, 176, 8352, 7872,
            "Assets/tpp/weapon/hag/Pictures/hg00_ammo0_def_c00_bsm.dds",
            "2cbc87bf5c9c879cf3f5d4c59b3103a683d87f158fa2487930426eb5c276ac6e", 0x156927ec8c789032UL, 0xb57127ec8c789032UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa2655ab986b43UL,
            "e38019bef3467e5930ff1ea5730c54e1fb0ce24ba4970e648f44520b879300b9", 96, 192, 288, 2912,
            "Assets/tpp/weapon/hag/Pictures/hg00_ammo1_def_c00_bsm.dds",
            "6e2c29ee645fe785b5b4eed82b13e8cd921dc1dbd29051bb1a7bb15cd135e3ce", 0x1568fb0ca82c4330UL, 0xb570fb0ca82c4330UL, 0x5718fb0ca82c4330UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbb2ef926bf91eUL,
            "a48be1ab703ec3e970afc9e1460fc1cad043a45cf18a01fd55995c7ec5e33bd2", 7440, 176, 7616, 7312,
            "Assets/tpp/weapon/hag/Pictures/hg01_ammo0_def_c00_bsm.dds",
            "97e1a78a2d721dcdf9696f002741a799125dbb9c1f4677a56f6e19df4daa4fd2", 0x156b6481988d75f5UL, 0xb5736481988d75f5UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb4aa8ead859c0UL,
            "eccb36b2a452e0c3ea85708719469447c8e9f2bc8c610abee9947baa82577d72", 96, 192, 288, 5904,
            "Assets/tpp/weapon/hag/Pictures/hg01_ammo1_def_c00_bsm.dds",
            "b8e6d813bac409b12099e2e3fdd1a5fdde0eecdea9b85587dc25bf6a26a2d49c", 0x156b31e75ab27389UL, 0xb57331e75ab27389UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9a78d1f031782UL,
            "47f04f63cd6166d7952213cf3673436695729d438b7432715f3a603b45d90861", 96, 176, 272, 7552,
            "Assets/tpp/weapon/hag/Pictures/hg06_ammo0_def_c00_bsm.dds",
            "8a719883c990122efefc6910b39404a60bdf084a425586a51456c5274cddbeab", 0x1569743af915d191UL, 0xb571743af915d191UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb92619e730ce9UL,
            "a9f95aa4d77b6f448a92a9f36568c3f886bbcf840976f51104678b42399fd17e", 11984, 176, 12160, 5872,
            "Assets/tpp/weapon/hag/Pictures/hg08_ammo0_def_c00_bsm.dds",
            "0d2cab0a376b294e692e243a1cfad363c693dba8e7edd9e92a80183a9c3db177", 0x1568ce241b47b579UL, 0xb570ce241b47b579UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa876d082bb304UL,
            "ab0574f51ed7904ad023cc1ffc5344b2328c6b54649372fbdfd862d656d34a80", 3056, 192, 3248, 5840,
            "Assets/tpp/weapon/hag/Pictures/hg08_ammo1_def_c00_bsm.dds",
            "86ea0f8c968116daf47281b3435ce25a7d87c7b2b83607c30c99c0f3996310db", 0x156bf3626503e8aaUL, 0xb573f3626503e8aaUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbe2f0f1e88feaUL,
            "7265b0694660055bc90faa8426638e3a672b933a7909f2520d49a9829ddfbb61", 96, 192, 288, 7152,
            "Assets/tpp/weapon/hag/Pictures/hg09_ammo0_def_c00_bsm.dds",
            "9e7f9838a6d6a94fab69204418907fa1083807f19b2de08c82cef54aa388333e", 0x156a2e61b42a5223UL, 0xb5722e61b42a5223UL, 0x571a2e61b42a5223UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb0672dfd386a6UL,
            "afd63158ff939b9a0c6f61de84c6703f08d388b7d1eee17ec1235c19c1d09f7a", 17520, 192, 17712, 7296,
            "Assets/tpp/weapon/hag/Pictures/hg09_ammo1_def_c00_bsm.dds",
            "b6826079a455fdaad920fb2709ca85c21f2da9029f6c1b04da92491dfac8ec30", 0x156997318c17e133UL, 0xb57197318c17e133UL, 0x571997318c17e133UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbbb3b8c7b83a9UL,
            "a1bdf0472533e09b66344751feb9404f700e26ad776d36ca13494e95f9b5cad1", 96, 192, 288, 3456,
            "Assets/tpp/weapon/hag/Pictures/hg10_ammo0_def_c00_bsm.dds",
            "aba1b9b4df420eb6b6b4b65cb1f58ea1918b4643cedd9ff4e950f869888c56b3", 0x1568ca5112532e53UL, 0xb570ca5112532e53UL, 0x5718ca5112532e53UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fab625c15f12c8UL,
            "30d862ba4852d54ed92c21730a144a4cc446cf9f42b20b1dea472566701bc982", 96, 192, 288, 3936,
            "Assets/tpp/weapon/hag/Pictures/hg10_ammo1_def_c00_bsm.dds",
            "a7955e3a3f0960b45b9ceaed5bc28a6dc79b390b24913c9b1eeb9847063977f6", 0x156997bb624034f1UL, 0xb57197bb624034f1UL, 0x571997bb624034f1UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbb36fd3a1437dUL,
            "ed7f42d08a893c345283e512aa83c1263ed80cdaee9a412604003bb7a53994f3", 96, 192, 288, 5904,
            "Assets/tpp/weapon/mis/Pictures/ms00_ammo0_def_c00_bsm.dds",
            "e5f0dc4f4986017284e4d9bc01442f3a7c15a3d85304a82cab81002e757552fb", 0x1568b95a93cf859bUL, 0xb570b95a93cf859bUL, 0x5718b95a93cf859bUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb6631a4606a01UL,
            "7ba3ba5b417cc8547e877ee8880889585a2b2fb2325dda0f45527c5b3fa09822", 96, 192, 288, 7472,
            "Assets/tpp/weapon/mis/Pictures/ms00_ammo1_def_c00_bsm.dds",
            "3ebaf2a2bad709e0e784b39149d7ae1fe39cfe740a37eb1f63434e4753fa35ec", 0x1568456d013e13e0UL, 0xb570456d013e13e0UL, 0x5718456d013e13e0UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8b1391faf8ceeUL,
            "7c1c92102117df78fd7efe8b699b5ba0603535099d2f77c4e9b3f15468014770", 96, 192, 288, 7744,
            "Assets/tpp/weapon/mis/Pictures/ms00_ammo2_def_c00_bsm.dds",
            "fbce256c820a4340d5fb213fd65840fc32316a0b67414695dc900c6d89df3ef3", 0x15689d40d5f6931eUL, 0xb5709d40d5f6931eUL, 0x57189d40d5f6931eUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fafd220b5b7e3dUL,
            "54c72a02a8adc024aeec6053a16e1badcc534625450da622791db4edf87414f7", 96, 192, 288, 3120,
            "Assets/tpp/weapon/mis/Pictures/ms01_ammo0_def_c00_bsm.dds",
            "c7a5180a4aa9b5c9b5eb43e6dc123464433d7a17751bc6e46c58c4029d2bfde3", 0x156b21c9b54e36b1UL, 0xb57321c9b54e36b1UL, 0x571b21c9b54e36b1UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb1ccc16c014ddUL,
            "7959a0c87ec899832e54da75dfaed657c06423869a8bf61d3918cfcdb248edf0", 11936, 192, 12128, 8000,
            "Assets/tpp/weapon/mis/Pictures/ms02_ammo0_def_c00_bsm.dds",
            "d484d2fe76b99ab9f4aba060f3a878afd24641cd1b4b8dc4fefe59f961d81195", 0x156bc337cd9a3793UL, 0xb573c337cd9a3793UL, 0x571bc337cd9a3793UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f94e08eb090394UL,
            "914ff7af4ee9b1f3d8e4b70ac75613e4aae0de34d796045ff13db3298b7178fa", 18016, 192, 18208, 7952,
            "Assets/tpp/weapon/mis/Pictures/ms02_ammo1_def_c00_bsm.dds",
            "fdb36e6ec7502cc6d7ece6d7a3a0c10cec138cfa7101125e039f999eab7c5fa5", 0x156a3c265ce99573UL, 0xb5723c265ce99573UL, 0x571a3c265ce99573UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f84553e3dc4776UL,
            "9ee8ee78fc59f87518f80a76683f4a7e73b4709ab1d16917ed99fc55d1564659", 16080, 208, 16288, 7424,
            "Assets/tpp/weapon/mis/Pictures/ms03_ammo0_def_c00_bsm.dds",
            "04b82f6a006d9a5abfa3e8bd5880414950d103915af82707e21fb63689f3a529", 0x1568b505753f12adUL, 0xb570b505753f12adUL, 0x5718b505753f12adUL);
    }

    static void AddReloadTexture(Dictionary<string, byte[]> outputs, string destination, Dictionary<ulong, byte[]> textures,
        ulong package, string packageHash, int header, int headerSize, int stream, int streamSize, string name, string digest,
        ulong texture, params ulong[] mips)
    {
        byte[] packed = textures[package];
        Require(Hash(packed) == packageHash, "Unsupported weapon material package: " + name);
        var firstStream = BitConverter.ToUInt64(packed, header - 16);
        textures.Add(texture, Slice(packed, header, headerSize));
        textures.Add(firstStream, Slice(packed, stream, streamSize));
        var spec = new TextureSpec(name, digest, texture, new[] { firstStream }.Concat(mips).ToArray());
        outputs.Add(SafeTarget(destination, name), DecodeTexture(textures, spec));
    }

    // Match the equipped receiver rather than substituting the default HG10.
    static void ImportHolsterModels(string game, string destination, Dictionary<string, byte[]> outputs)
    {
        ImportHolsterTextures(game, destination, outputs);
        {
            var packages = ReadArchive(Path.Combine(game, "master", "chunk0.dat"),
                0x522836316a16fd39UL, 0x5229decd9efaf8afUL);
            AddReloadModel(outputs, destination, packages[0x5229decd9efaf8afUL],
                "Assets/tpp/weapon/flt/Scenes/fl01_main0_def.fmdl", "aa73dd186f958c1340ecb859a8292ce60e2d791bad762de8ebc72c15d0f44050");
            AddReloadModel(outputs, destination, packages[0x522836316a16fd39UL],
                "Assets/tpp/weapon/smg/Scenes/sm00_main0_def.fmdl", "5fa9ceb5abda6b59842ae523f8117f3f1421268e8d324d3fc8acac0ecc80edf8");
        }
        {
            var packages = ReadArchive(Path.Combine(game, "master", "chunk1.dat"),
                0x52280b3daa0f809dUL, 0x5228478c9feded93UL, 0x5228e2d5dc865d1aUL, 0x5228e443b30b7f0dUL,
                0x5228ebbff3089de9UL, 0x5228f16815ab9219UL, 0x5229492ccd6531f1UL, 0x5229563a85322b9dUL,
                0x522960d35fe2e274UL, 0x52297dee267c9f5aUL, 0x522997cab676a3cdUL, 0x5229ac357eb5f6aaUL,
                0x5229d686ee485862UL, 0x5229e38ee175e846UL, 0x522a03e71bd5a2c3UL, 0x522a24668a23a0baUL,
                0x522a561b71c54d04UL, 0x522a9190fa14a7b4UL, 0x522ab0ea2093f2aeUL, 0x522acc6fb55f915bUL,
                0x522b9b0671b5789bUL, 0x522be8368207f009UL, 0x522bfac84ece7eb9UL);
            AddReloadModel(outputs, destination, packages[0x522ab0ea2093f2aeUL],
                "Assets/tpp/weapon/hag/Scenes/hg00_main0_def.fmdl", "3ab7cd4b1e2519a177e48ed1c435eb3a1e9d02a065ccce3278646104cfca9e5f");
            AddReloadModel(outputs, destination, packages[0x52280b3daa0f809dUL],
                "Assets/tpp/weapon/hag/Scenes/hg00_main1_def.fmdl", "50cbe8b83e33d6705036b560044c5fd8aa5fffcd554d3f07bdc807a48386fd0a");
            AddReloadModel(outputs, destination, packages[0x522997cab676a3cdUL],
                "Assets/tpp/weapon/hag/Scenes/hg00_main2_def.fmdl", "fa348c8bf8772738497dc87272b3b8c840fced99f06f08be0fe56f5a133f160b");
            AddReloadModel(outputs, destination, packages[0x5229ac357eb5f6aaUL],
                "Assets/tpp/weapon/hag/Scenes/hg01_main0_def.fmdl", "d527b2f99db12fce2e4e31b8633aa9c5489c26837afc19ee6a79da037751d144");
            AddReloadModel(outputs, destination, packages[0x522a561b71c54d04UL],
                "Assets/tpp/weapon/hag/Scenes/hg01_main1_def.fmdl", "8b4ef8db59a1d337a3db0fe3efd961a5630c53a813bc9de890f0a139c2e0bdbc");
            AddReloadModel(outputs, destination, packages[0x5229563a85322b9dUL],
                "Assets/tpp/weapon/hag/Scenes/hg01_main2_def.fmdl", "0a51b8e32bd477a4778f875c96fff67e4023ee37d518478ed0e7d5b970c98290");
            AddReloadModel(outputs, destination, packages[0x5228ebbff3089de9UL],
                "Assets/tpp/weapon/hag/Scenes/hg01_main3_def.fmdl", "57f42ee9e347a304322ed08a30a8a808b37634777bbc4f473a28dc0a28de3556");
            AddReloadModel(outputs, destination, packages[0x5228478c9feded93UL],
                "Assets/tpp/weapon/hag/Scenes/hg01_main4_def.fmdl", "e4436d649a9ec474c74432cc220bd23553681cabb6153004d16abcfbeb327a79");
            AddReloadModel(outputs, destination, packages[0x522a24668a23a0baUL],
                "Assets/tpp/weapon/hag/Scenes/hg02_main0_def.fmdl", "7ff41c562ae743248a1ea532c36e23b84a4f7fde31e0c7202a520d5def1b29fa");
            AddReloadModel(outputs, destination, packages[0x5229d686ee485862UL],
                "Assets/tpp/weapon/hag/Scenes/hg06_main0_def.fmdl", "b29c37f7a97ea3cc2b0167506e1af6a810c73586ff0561daaa93b1d79458926f");
            AddReloadModel(outputs, destination, packages[0x522acc6fb55f915bUL],
                "Assets/tpp/weapon/hag/Scenes/hg06_main1_def.fmdl", "d33b99ee9995ddebfc79398171883e4f63ef09ea38c30a0d8e9f1419fe6567ea");
            AddReloadModel(outputs, destination, packages[0x522b9b0671b5789bUL],
                "Assets/tpp/weapon/hag/Scenes/hg07_main0_def.fmdl", "8b0f356e57d28da1b4534f8cd552553a396fcc7e13198d1671824b6fefa6e189");
            AddReloadModel(outputs, destination, packages[0x522a03e71bd5a2c3UL],
                "Assets/tpp/weapon/hag/Scenes/hg07_main2_def.fmdl", "b1c32d8365336c2d82e784303cb6678595c690ca813b21559334be6c62922ebb");
            AddReloadModel(outputs, destination, packages[0x5228e443b30b7f0dUL],
                "Assets/tpp/weapon/hag/Scenes/hg07_main4_def.fmdl", "b742ae3fce55fdfdeaaafbf928502bd3de8b139d20637b43dda8521b38069d58");
            AddReloadModel(outputs, destination, packages[0x522a9190fa14a7b4UL],
                "Assets/tpp/weapon/hag/Scenes/hg08_main0_def.fmdl", "7bfbf1626bbf10773f68a83e35955fda9854eb6234cc6f08d2e1ed710b805e66");
            AddReloadModel(outputs, destination, packages[0x522bfac84ece7eb9UL],
                "Assets/tpp/weapon/hag/Scenes/hg08_main1_def.fmdl", "a1b6905026ed45e9899061debbf675ad9539ebec8d629a285fb9c0d6280c9c58");
            AddReloadModel(outputs, destination, packages[0x52297dee267c9f5aUL],
                "Assets/tpp/weapon/hag/Scenes/hg09_main0_def.fmdl", "ec5babf1b6dbcc2627941ef394ad5dcf9f576a9241b85f7a5481cfaf048de574");
            AddReloadModel(outputs, destination, packages[0x522960d35fe2e274UL],
                "Assets/tpp/weapon/hag/Scenes/hg10_main1_def.fmdl", "62c45542c4d9319a99d38c190ffc4346459afe7348793093d66fe39c8e481161");
            AddReloadModel(outputs, destination, packages[0x522be8368207f009UL],
                "Assets/tpp/weapon/smg/Scenes/sm00_main1_def.fmdl", "c88dcb916421b78376bab898b295951b4dbbbb1d9f8c8936b34711052d354c20");
            AddReloadModel(outputs, destination, packages[0x5228e2d5dc865d1aUL],
                "Assets/tpp/weapon/smg/Scenes/sm01_main0_def.fmdl", "2fb96c3c62c5a8b4f1fbb3d7e7014f3655bd1772ba22347e35429726e15b861e");
            AddReloadModel(outputs, destination, packages[0x5229e38ee175e846UL],
                "Assets/tpp/weapon/smg/Scenes/sm02_main0_def.fmdl", "12f06267f155e261efc15b80914b1562e3b35fdd902f2277ba210b931020bdc4");
            AddReloadModel(outputs, destination, packages[0x5228f16815ab9219UL],
                "Assets/tpp/weapon/smg/Scenes/sm02_main1_def.fmdl", "1b96e94f847d47edc4114b8ede2715bf0821afbcd775215185426795cb05cabe");
            AddReloadModel(outputs, destination, packages[0x5229492ccd6531f1UL],
                "Assets/tpp/weapon/smg/Scenes/sm02_main2_def.fmdl", "35400dbcde2791e3c14ea7e9ca576d14102eb0397bd6ff3d5c2f624bc3cc2cd7");
        }
    }

    static void ImportHolsterTextures(string game, string destination, Dictionary<string, byte[]> outputs)
    {
        var textures = new Dictionary<ulong, byte[]>();
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "chunk1.dat"),
            0xb2f818259ad3a621UL, 0xb2f863f24db3be13UL, 0xb2f864bc78b786dcUL, 0xb2f88f37cfd68bb1UL,
            0xb2f8ac9cef33331cUL, 0xb2f8b5106a83217fUL, 0xb2f8ba4b5e0f701aUL, 0xb2f8d370ec8c3517UL,
            0xb2f8f2c86c6d3c87UL, 0xb2f94c2f11424aa8UL, 0xb2f969fa837020d1UL, 0xb2f9739f448932f2UL,
            0xb2f97d9b88ef8974UL, 0xb2f98794924bc2cfUL, 0xb2fa2f360712febcUL, 0xb2fa358b3b460377UL,
            0xb2faf38a12db5fceUL, 0xb2fb00867cdac2e5UL, 0xb2fb23e9c8628a3eUL, 0xb2fb26e732156fb5UL,
            0xb2fb44b695023cf1UL, 0xb2fba9ff1a4c3773UL, 0xb2fbaff8bd789eacUL, 0xb2fbbbf781ab0e11UL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture0.dat"),
            0x5718429fd48ceab8UL, 0x57184596cbaaff3fUL, 0x57189a375f6c9a73UL, 0x5718a3b64e54b68cUL,
            0x5718a808e6e2d11eUL, 0x5718d85e3c44bc92UL, 0x571901d5e2016e2bUL, 0x57191607ef9c4dc2UL,
            0x571952c900de722cUL, 0x57197dfec0ebc30aUL, 0x57199a4749763f00UL, 0x5719ab06996d356eUL,
            0x5719c865cb359e85UL, 0x5719f1bac731e2ffUL, 0x571a30336252372dUL, 0x571a4017d909303aUL,
            0x571a49eb06aad048UL, 0x571a943775081aa5UL, 0x571b1314929a5607UL, 0x571b41736a02feb2UL,
            0x571b714650b91eedUL, 0x571b9d67da4bed8cUL, 0xb570429fd48ceab8UL, 0xb5704596cbaaff3fUL,
            0xb5709a375f6c9a73UL, 0xb570a3b64e54b68cUL, 0xb570a808e6e2d11eUL, 0xb570d85e3c44bc92UL,
            0xb57101d5e2016e2bUL, 0xb5711607ef9c4dc2UL, 0xb57152c900de722cUL, 0xb5717dfec0ebc30aUL,
            0xb5719a4749763f00UL, 0xb571ab06996d356eUL, 0xb571c865cb359e85UL, 0xb571f1bac731e2ffUL,
            0xb57230336252372dUL, 0xb5724017d909303aUL, 0xb57249eb06aad048UL, 0xb572943775081aa5UL,
            0xb5731314929a5607UL, 0xb57341736a02feb2UL, 0xb573714650b91eedUL, 0xb5739d67da4bed8cUL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture2.dat"),
            0x571a6b9e910908f7UL, 0xb5726b9e910908f7UL)) textures.Add(entry.Key, entry.Value);
        foreach (var entry in ReadArchive(Path.Combine(game, "master", "texture3.dat"),
            0x5718388d32822689UL, 0xb570388d32822689UL)) textures.Add(entry.Key, entry.Value);
        AddReloadTexture(outputs, destination, textures, 0xb2fb26e732156fb5UL,
            "5c54e9bf01424d4ac42124ba4ffa4b7fac932c9a57a32bf4834210c59035eda6", 96, 208, 304, 31040,
            "Assets/tpp/weapon/hag/Pictures/hg00_main0_def_c00_bsm.dds",
            "121da636467c344fdb0f9b328b95e138c930e9fa367d21ac621c2538c38d62f7", 0x15684596cbaaff3fUL, 0xb5704596cbaaff3fUL, 0x57184596cbaaff3fUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f818259ad3a621UL,
            "6373a6cc61bf74527cfffd8bc4af8bde319fbf715996a37c7bafda63f5e0ce78", 96, 208, 304, 24592,
            "Assets/tpp/weapon/hag/Pictures/hg00_main1_def_c00_bsm.dds",
            "c0b2a9c1ff49e11daa08d62be1a10703ea6ec56395f7a05f6a3384458a2e289f", 0x156a943775081aa5UL, 0xb572943775081aa5UL, 0x571a943775081aa5UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f864bc78b786dcUL,
            "289d83c27dd8617d91a82ce4fe886d9c3a7ec3af5788bf1e01fa669ad8ba914b", 96, 208, 304, 26992,
            "Assets/tpp/weapon/hag/Pictures/hg00_main2_def_c00_bsm.dds",
            "3210e4a1bf9d38beb7b0812ce2c979b8053564afc214333f90f852b3d095e83a", 0x156901d5e2016e2bUL, 0xb57101d5e2016e2bUL, 0x571901d5e2016e2bUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f94c2f11424aa8UL,
            "721852a8d055a22fee050eea80efe12bbf69b9dd086643d4f36a31052d560733", 96, 208, 304, 29088,
            "Assets/tpp/weapon/hag/Pictures/hg01_main0_def_c00_bsm.dds",
            "ec5b9cf45b1191cf6299370f52cd32ba4350fbe8a1b87b39f6d8ed748064c872", 0x156952c900de722cUL, 0xb57152c900de722cUL, 0x571952c900de722cUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbaff8bd789eacUL,
            "a2eb9392bdc13919cd0ee3a8cff13f2993e32e35fc70113aaddd63c74d2263e6", 96, 208, 304, 27808,
            "Assets/tpp/weapon/hag/Pictures/hg01_main1_def_c00_bsm.dds",
            "a36f80f103fbf2155428a0e59f599a9ae764517e02d27d5455b8cc39b0db5909", 0x15691607ef9c4dc2UL, 0xb5711607ef9c4dc2UL, 0x57191607ef9c4dc2UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb44b695023cf1UL,
            "38674d2006ed1206b48c60e78dd04a1f28832258dec368d9fb1907657a9cc41f", 96, 208, 304, 27248,
            "Assets/tpp/weapon/hag/Pictures/hg01_main2_def_c00_bsm.dds",
            "7d64c86c134517f5f96aed929e2b19c089237bf5c56fbf36093bb2f9b7159846", 0x156b1314929a5607UL, 0xb5731314929a5607UL, 0x571b1314929a5607UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb23e9c8628a3eUL,
            "b03a1b5c5c7189f0c83825f066eea1c5575918a30f927234f01ce404f4fb85a1", 96, 208, 304, 27264,
            "Assets/tpp/weapon/hag/Pictures/hg01_main3_def_c00_bsm.dds",
            "10aa3a5161066dbdaa26c0fc39a698f2589c0fe7a0f3cad24efaefe80a0b4396", 0x156b9d67da4bed8cUL, 0xb5739d67da4bed8cUL, 0x571b9d67da4bed8cUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa358b3b460377UL,
            "c98249a310b359c8213735cc0241704fcf3584061bd43a2e4ba219dccf0daaa2", 96, 208, 304, 26672,
            "Assets/tpp/weapon/hag/Pictures/hg01_main4_def_c00_bsm.dds",
            "e6293b6ea512adc1d5beb5a4611fc264b785915a8600a5ed1e493c9600496e7f", 0x1568d85e3c44bc92UL, 0xb570d85e3c44bc92UL, 0x5718d85e3c44bc92UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f97d9b88ef8974UL,
            "5172f91f0266b7de04574bf2ff6e9eadce6137024dbe889b02ac78fdcba55f3c", 96, 208, 304, 30512,
            "Assets/tpp/weapon/hag/Pictures/hg02_main0_def_c00_bsm.dds",
            "4b74c70d8f493c7a02660ec21db41eb9f0e9ed445fe51f91ecedcd004bc77707", 0x15689a375f6c9a73UL, 0xb5709a375f6c9a73UL, 0x57189a375f6c9a73UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8b5106a83217fUL,
            "81a0cffb887641c3613ef6bb55b46a845b65885ae769299150763360f8815747", 96, 208, 304, 27360,
            "Assets/tpp/weapon/hag/Pictures/hg06_main0_def_c00_bsm.dds",
            "91e253c1b5aa5224d767898c48d96e4a4d765016a79d16be9f1c3c324c5df50e", 0x156a49eb06aad048UL, 0xb57249eb06aad048UL, 0x571a49eb06aad048UL);
        AddReloadTexture(outputs, destination, textures, 0xb2faf38a12db5fceUL,
            "640f0038cd26b42acefd72e525b0f64c91727b1018913cb1d13baecaa224a11f", 96, 208, 304, 26688,
            "Assets/tpp/weapon/hag/Pictures/hg06_main1_def_c00_bsm.dds",
            "28cd1c4387a09aeeecd202cf02b7c7b1fd604e6baeb5f906d1ec3d3528641a4f", 0x1569c865cb359e85UL, 0xb571c865cb359e85UL, 0x5719c865cb359e85UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f863f24db3be13UL,
            "f362195e0f056893f33b46b543432bfeb76aba248a32062f61460b467305afb9", 96, 208, 304, 31008,
            "Assets/tpp/weapon/hag/Pictures/hg07_main0_def_c00_bsm.dds",
            "da213d82422c36a4a91f7818a1bfc849e13dd551f425a29da16324b39c8856f1", 0x156b41736a02feb2UL, 0xb57341736a02feb2UL, 0x571b41736a02feb2UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f98794924bc2cfUL,
            "52bfe2c3f3d4929dd503cf0a35b7c36281b431d94a8b2d72f14868162e96c530", 20560, 208, 20768, 27616,
            "Assets/tpp/weapon/hag/Pictures/hg07_main2_def_c00_bsm.dds",
            "09ec886f657af8b2e434515fde7d8dcdcca78c1f47e73217ab38b456ce2b20c8", 0x1569ab06996d356eUL, 0xb571ab06996d356eUL, 0x5719ab06996d356eUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8f2c86c6d3c87UL,
            "51509eaea6a7b2bf5065de6e7947a48a571b8bed3990e5f597cff48086c949c6", 20560, 208, 20768, 27856,
            "Assets/tpp/weapon/hag/Pictures/hg07_main4_def_c00_bsm.dds",
            "a15c7ea7dbcc147f7e7a29b695fe7fcec94c4afc4dfb92d2c13f7c195c0ea83c", 0x1568a3b64e54b68cUL, 0xb570a3b64e54b68cUL, 0x5718a3b64e54b68cUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fbbbf781ab0e11UL,
            "c9a1c6765c4a2a25649855613173a9fd174ae93883670406f9ec3b890f07bdfc", 96, 208, 304, 21328,
            "Assets/tpp/weapon/hag/Pictures/hg08_main0_def_c00_bsm.dds",
            "f0043d2c3817351519fed6fd28ad03052c67e7eb625561f5f127d92172729869", 0x1568388d32822689UL, 0xb570388d32822689UL, 0x5718388d32822689UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f88f37cfd68bb1UL,
            "bee52a965f0b300618bb807fef75684faeaef0b23406e905df75403745e7c8d0", 96, 208, 304, 32128,
            "Assets/tpp/weapon/hag/Pictures/hg08_main1_def_c00_bsm.dds",
            "23ddf752f4d544bafb040479da9c65b164119e39ea664c8a7540aae9df0d1155", 0x156a4017d909303aUL, 0xb5724017d909303aUL, 0x571a4017d909303aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8ba4b5e0f701aUL,
            "609a1886452f211e02108f5c521c2843872afc28747364e8e2907c05d6913cf1", 96, 208, 304, 33456,
            "Assets/tpp/weapon/hag/Pictures/hg09_main0_def_c00_bsm.dds",
            "9247d5cbe3b3e990f126281516153db8d8a58cb853e5bb2bcf2f85912205d5aa", 0x15697dfec0ebc30aUL, 0xb5717dfec0ebc30aUL, 0x57197dfec0ebc30aUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8ac9cef33331cUL,
            "e677aaaab86e7444bf451d299cbe9dc36e52c9577ad91a8c7b08ca7726662850", 96, 208, 304, 30080,
            "Assets/tpp/weapon/hag/Pictures/hg10_main1_def_c00_bsm.dds",
            "a2768e2df65a69506d185b120155649c9c6a8f720465e705277003fe0162c830", 0x1568429fd48ceab8UL, 0xb570429fd48ceab8UL, 0x5718429fd48ceab8UL);
        AddReloadTexture(outputs, destination, textures, 0xb2fba9ff1a4c3773UL,
            "09edf5bf7be288a9fc55b28b5679d82806a67fb67884e0f31c6f00f0cc79f893", 96, 208, 304, 32128,
            "Assets/tpp/weapon/smg/Pictures/sm00_main0_def_c00_bsm.dds",
            "bc14e0eb110767a138433b1e8f7b2cf7fcf0070aad686ad91640623a7c0a4ae3", 0x156a30336252372dUL, 0xb57230336252372dUL, 0x571a30336252372dUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fa2f360712febcUL,
            "82a45de8174bf42bb6edfdaec56ae781cb92f4ff6fcc4b45114dae0140c1a2b1", 96, 208, 304, 27824,
            "Assets/tpp/weapon/smg/Pictures/sm00_main1_def_c00_bsm.dds",
            "71a34da4667079d4ed9af7f5cf73f463e62898147daeb4cf72baa843defb72ce", 0x156b714650b91eedUL, 0xb573714650b91eedUL, 0x571b714650b91eedUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f8d370ec8c3517UL,
            "0c1939a4d8c7433fc97d565bca42d718669fe113b9a8f77024f955f05a25c6f2", 96, 208, 304, 31024,
            "Assets/tpp/weapon/smg/Pictures/sm01_main0_def_c00_bsm.dds",
            "fd5172f3a9494cd3f531edcaa2eee1c64373c0eb6931670723614150567662d5", 0x1569f1bac731e2ffUL, 0xb571f1bac731e2ffUL, 0x5719f1bac731e2ffUL);
        AddReloadTexture(outputs, destination, textures, 0xb2f969fa837020d1UL,
            "875d4926c362828e8fe7c6ff3c6e518d10c68c13b56e7b5783ef9ae5ffc73fdc", 96, 208, 304, 28528,
            "Assets/tpp/weapon/smg/Pictures/sm02_main0_def_c00_bsm.dds",
            "2a0e41da49b142e435a347de8e6c70f1303f727749108e545f24daf9bbdba106", 0x1568a808e6e2d11eUL, 0xb570a808e6e2d11eUL, 0x5718a808e6e2d11eUL);
        AddReloadTexture(outputs, destination, textures, 0xb2fb00867cdac2e5UL,
            "b873d2479bc8b577054f64cdd8cf2a3dcde90d758b6f4f2aee8bebdf106be639", 96, 208, 304, 28672,
            "Assets/tpp/weapon/smg/Pictures/sm02_main1_def_c00_bsm.dds",
            "7963b55469c2b13c5cd54b7f13c033e01e73157ee71ed2bd4373389bced34e22", 0x156a6b9e910908f7UL, 0xb5726b9e910908f7UL, 0x571a6b9e910908f7UL);
        AddReloadTexture(outputs, destination, textures, 0xb2f9739f448932f2UL,
            "a17895b15abc758268b639c3f4f6a76389b6ef006a892a8e2232cf2e07344200", 96, 208, 304, 28672,
            "Assets/tpp/weapon/smg/Pictures/sm02_main2_def_c00_bsm.dds",
            "1d57fbd1b1afee326460c60b010f0e13f8e134977aeb55461d126b61a6f0d11f", 0x15699a4749763f00UL, 0xb5719a4749763f00UL, 0x57199a4749763f00UL);
    }
}
