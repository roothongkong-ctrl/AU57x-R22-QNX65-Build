// SPDX-License-Identifier: GPL-3.0-only
// Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI)
// Offline interoperability test only, no actual authentication.
use iap2_csm::CsmMessage;
use iap2_csm::messages::{wifi::*,car_play::*};
fn main(){
    let cfg=AccessoryWiFiConfigurationInformation{
        ssid:Some("fixture".into()),passphrase:Some("fixture-pass".into()),
        security_type:AccessoryWiFiSecurityType::Wpa2OrWpa3Transition,channel:11
    };
    let raw=cfg.encode();
    assert_eq!(AccessoryWiFiConfigurationInformation::decode(&raw).unwrap(),cfg);
    let expected=std::fs::read("output/wifi5703.bin").unwrap();
    assert_eq!(raw,expected);
    let session=CarPlayStartSession{
        wired_attributes:None,
        wireless_attributes:Some(CarPlayStartSessionWirelessAttributes{
            wifi_ssid:Some("fixture".into()),passphrase:Some("fixture-pass".into()),
            channel:Some(11),ip_address:vec!["192.0.2.1".into()],
            security_type:Some(CarPlayWiFiSecurityType::Wpa3Transition)
        }),
        port:Some(15000),device_identifier:None,public_key:Some("fixture-public-key".into()),
        source_version:Some("320.17".into()),sdk_version:None,asset:None,supports_mutual_authentication:None
    };
    let expected=std::fs::read("output/start4301.bin").unwrap();
    assert_eq!(session.encode(),expected);
    // Do not silently replace target WPA2 4301 behavior with LIVI's different enum.
    assert!(CarPlayWiFiSecurityType::from_u8(2).is_none());
    println!("LIVI_SHARED_CODEC_TWO_FRAMES_MATCH; SECURITY_ENUM_DIFFERENCE_RETAINED");
}
