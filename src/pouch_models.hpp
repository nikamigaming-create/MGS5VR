#pragma once

namespace mgs5vr {
enum class CarryShape {retail,tablet,foldedCarton};
struct PouchAsset {const char* model{};const char* diffuse{};CarryShape shape{};};
inline PouchAsset pouchAsset(unsigned id){
    switch(id){
    // The retail medicine registrations have no FMDL. All three inventory
    // images depict an oblong tablet with a single score across its middle.
    case 483: case 484: case 485:
        return {nullptr,"scored-tablet",CarryShape::tablet};
    // The native wearable carton is already unfolded at bind pose. Present
    // the folded cardboard while carried; the native slot owns deployment.
    case 456: case 457: case 458: case 459: case 460: case 461: case 462:
    case 463: case 464: case 465: case 466: case 467: case 468: case 469:
    case 470: case 471: case 472: case 473: case 474:
        return {nullptr,"Assets/tpp/item/cbx/Pictures/cbx0_main0_def_c00_bsm.dds",CarryShape::foldedCarton};
    // TimeCigarette
    case 451:
        return {"Assets/tpp/item/psi/Scenes/psi0_main0_def.fmdl","Assets/tpp/item/psi/Pictures/psi0_main0_def_c00_bsm.dds"};
    // Nvg
    case 492:
        return {"Assets/tpp/item/thm/Scenes/thm0_main0_def.fmdl","Assets/tpp/item/thm/Pictures/thm0_main0_def_c00_bsm.dds"};
    // Magazine
    case 349:
        return {"Assets/tpp/weapon/amo/Scenes/am00_main0_def.fmdl","Assets/tpp/weapon/amo/Pictures/am00_main0_def_c00_bsm.dds"};
    // DMine, DMine_G01, DMine_G02, DMine_G03
    case 413: case 414: case 415: case 416:
        return {"Assets/tpp/weapon/put/Scenes/pt01_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt01_main0_def_c00_bsm.dds"};
    // C4, C4_G01, C4_G02, C4_G03, C4_G04
    case 391: case 392: case 393: case 394: case 395:
        return {"Assets/tpp/weapon/put/Scenes/pt02_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt02_main0_def_c00_bsm.dds"};
    // AntitankMine, AntitankMine_G01, AntitankMine_G02
    case 421: case 422: case 423:
        return {"Assets/tpp/weapon/put/Scenes/pt03_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt03_main0_def_c00_bsm.dds"};
    // SleepingGusMine, SleepingGusMine_G01, SleepingGusMine_G02
    case 417: case 418: case 419:
        return {"Assets/tpp/weapon/put/Scenes/pt04_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt04_main0_def_c00_bsm.dds"};
    // CaptureCage, CaptureCage_G01, CaptureCage_G02
    case 409: case 410: case 411:
        return {"Assets/tpp/weapon/put/Scenes/pt05_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt05_main0_def_c00_bsm.dds"};
    // ElectromagneticNetMine, ElectromagneticNetMine_G01, ElectromagneticNetMine_G02
    case 425: case 426: case 427:
        return {"Assets/tpp/weapon/put/Scenes/pt06_main0_def.fmdl","Assets/tpp/weapon/put/Pictures/pt06_main0_def_c00_bsm.dds"};
    // ActiveDecoy, ActiveDecoy_G01, ActiveDecoy_G02, Decoy, Decoy_G01, Decoy_G02, ShockDecoy, ShockDecoy_G01, ShockDecoy_G02
    case 397: case 398: case 399: case 401: case 402: case 403: case 405: case 406: case 407:
        return {"Assets/tpp/weapon/put/Scenes/pt07_main0_sta.fmdl","Assets/tpp/weapon/put/Pictures/pt07_main0_def_c00_bsm.dds"};
    // SleepingGusGrenade, SleepingGusGrenade_G01, SleepingGusGrenade_G02, SmokeGrenade, SmokeGrenade_G01, SmokeGrenade_G02, SmokeGrenade_G03, SmokeGrenade_G04, SupplyFlareGrenade, SupplyFlareGrenade_G01, SupplyFlareGrenade_G02, SupportHeliFlareGrenade, SupportHeliFlareGrenade_G01, SupportHeliFlareGrenade_G02
    case 357: case 358: case 359: case 360: case 361: case 364: case 365: case 366: case 368: case 369: case 370: case 377: case 378: case 379:
        return {"Assets/tpp/weapon/thr/Scenes/tr00_main0_def.fmdl","Assets/tpp/weapon/thr/Pictures/tr00_main0_def_c00_bsm.dds"};
    // Grenade, Grenade_G01, Grenade_G02, Grenade_G03, Grenade_G04, Grenade_G05
    case 350: case 351: case 352: case 353: case 354: case 355:
        return {"Assets/tpp/weapon/thr/Scenes/tr01_main0_def.fmdl","Assets/tpp/weapon/thr/Pictures/tr01_main0_def_c00_bsm.dds"};
    // StunGrenade, StunGrenade_G01, StunGrenade_G02, StunGrenade_G03
    case 372: case 373: case 374: case 375:
        return {"Assets/tpp/weapon/thr/Scenes/tr02_main0_def.fmdl","Assets/tpp/weapon/thr/Pictures/tr02_main0_def_c00_bsm.dds"};
    // MolotovCocktail, MolotovCocktail_G01, MolotovCocktail_G02
    case 382: case 383: case 384:
        return {"Assets/tpp/weapon/thr/Scenes/tr03_main1_def.fmdl","Assets/tpp/weapon/thr/Pictures/tr03_main1_def_c00_bsm.dds"};
    // Kibidango, Kibidango_G01, Kibidango_G02
    case 387: case 388: case 389:
        return {"Assets/tpp/weapon/thr/Scenes/tr05_main0_def.fmdl","Assets/tpp/weapon/thr/Pictures/tr05_main0_def_c00_bsm.dds"};
    default:return {};
    }
}
}
