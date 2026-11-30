use iap2_csm::CsmMessage;
use iap2_csm::messages::{car_play::CarPlayStartSession,wifi::{AccessoryWiFiConfigurationInformation,SecurityType}};
fn main(){
 let root=std::path::PathBuf::from(std::env::args_os().nth(1).expect("directory"));
 let w=std::fs::read(root.join("wifi.bin")).unwrap();
 let s=std::fs::read(root.join("start.bin")).unwrap();
 let wifi=AccessoryWiFiConfigurationInformation::decode(&w).expect("5703");
 let start=CarPlayStartSession::decode(&s).expect("4301");
 assert_eq!(wifi.ssid.as_deref(),Some("LAB-ONLY"));
 assert_eq!(wifi.passphrase.as_deref(),Some("not-a-real-password"));
 assert_eq!(wifi.security_type,SecurityType::WpaWpa2);
 assert_eq!(wifi.channel,11);
 let ap=start.wireless_attributes.expect("wireless group");
 assert_eq!(ap.wifi_ssid.as_deref(),wifi.ssid.as_deref());
 assert_eq!(ap.passphrase.as_deref(),wifi.passphrase.as_deref());
 assert_eq!(ap.channel,Some(11));
 assert_eq!(ap.security_type,Some(2));
 assert_eq!(ap.ip_address,vec!["192.0.2.1".to_owned()]);
 assert_eq!(start.port,Some(15000));
 assert_eq!(start.device_identifier.as_deref(),Some("LAB-DEVICE"));
 assert_eq!(start.public_key.as_deref(),Some("LAB-PUBLIC-IDENTITY"));
 assert_eq!(start.source_version.as_deref(),Some("320.17"));
 assert!(CarPlayStartSession::decode(&w).is_err());
 println!("AU57X_LUKA_CROSS_CODEC_PASS");
}
