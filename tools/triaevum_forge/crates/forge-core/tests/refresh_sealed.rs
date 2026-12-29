// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! Update of a sealed package (AppImage, Flatpak). Its runtime cannot be
//! renamed: the update checks and keeps the one under its packaged name. A
//! file of its own because it sets the environment.
#![cfg(target_os = "linux")]

mod common;
#[path = "common/update.rs"]
mod update;

use common::{host, FakeRuntime, Fixture};
use forge_base::hashing::sha256_hex;
use forge_base::CancelToken;
use forge_core::refresh::{refresh_installation, RefreshRequest};
use forge_core::state::{inspect, InspectRequest, InstallationState};
use update::{assert_kept, receipt, replace_package, sentinels, set_version};

#[test]
fn a_sealed_package_is_updated_under_its_packaged_name() {
    let mut fixture = Fixture::new();
    let root = fixture.package.parent().unwrap().to_path_buf();
    let sealed = root.join("AppDir/usr/lib/triaevum");
    std::fs::create_dir_all(sealed.parent().unwrap()).unwrap();
    std::fs::rename(&fixture.package, &sealed).unwrap();
    fixture.package = sealed;
    std::env::set_var("XDG_DATA_HOME", root.join("home"));
    set_version(&fixture, "0.8.0");
    fixture.install(&FakeRuntime::default(), &mut Vec::new()).unwrap();
    // The player's folder is outside the package; the helpers look inside it.
    let activation = root.join("home").join(forge_catalog::title::active().data_namespace);
    std::os::unix::fs::symlink(activation.join("data"), fixture.data()).unwrap();
    let kept = sentinels(&fixture);

    let runtime = b"fake runtime 2";
    replace_package(&fixture, Some("0.8.1"), runtime, b"MZ fake title plugin 2");
    let request = RefreshRequest::package(&fixture.package);
    let result =
        refresh_installation(&request, &FakeRuntime::default(), &mut |_, _| {}, &CancelToken::new()).unwrap();
    assert_eq!(result["status"], "updated");
    let state = inspect(&InspectRequest::package(&fixture.package));
    assert!(matches!(state, InstallationState::Ready { .. }), "{state:?}");
    assert_eq!(receipt(&fixture)["runtime_sha256"], sha256_hex(runtime));
    assert_eq!(std::fs::read(fixture.package.join(host().runtime)).unwrap(), runtime);
    assert!(!fixture.package.join(host().installed_runtime()).exists(), "never renamed");
    assert_kept(&kept);
}
