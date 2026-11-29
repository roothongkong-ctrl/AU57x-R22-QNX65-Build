"""Separate wire contracts before choosing a Bluetooth-to-daemon route.
Review only: no sockets, OEM calls, authentication or installation.
Congo: pinned technical reference section 5; exact header remains unknown.
R45: mu1005_rf_ingress.c normalized header and completion-ACK contract.
"""
from dataclasses import dataclass
from enum import Enum
import unittest

class Wire(Enum):
    R45="r45-normalized"
    R45_ACK="r45-completion-ack"
    CONGO="congo-original"

@dataclass(frozen=True)
class Contract:
    name: Wire
    header_bytes: int | None
    type4: str
    requires_native_evidence: bool

CONTRACTS={
    Wire.R45:Contract(Wire.R45,8,"unused",False),
    Wire.R45_ACK:Contract(Wire.R45_ACK,8,"tx-complete",False),
    Wire.CONGO:Contract(Wire.CONGO,None,"connect-out",True),
}

def choose(bridge:Wire, daemon:Wire):
    # Protocol identity is never inferred from the shared localhost port.
    if not isinstance(bridge,Wire) or not isinstance(daemon,Wire):
        return "unknown"
    if bridge is not daemon:
        return "adapter-required"
    if CONTRACTS[bridge].requires_native_evidence:
        return "wire-evidence-required"
    return "review-match-only"

class TestContract(unittest.TestCase):
    def test_original_donor_not_r45(self):
        for bridge in (Wire.R45,Wire.R45_ACK):
            self.assertEqual(choose(bridge,Wire.CONGO),"adapter-required")
            self.assertEqual(choose(Wire.CONGO,bridge),"adapter-required")
        self.assertNotEqual(CONTRACTS[Wire.R45_ACK].type4,CONTRACTS[Wire.CONGO].type4)
    def test_no_implicit_ack_upgrade(self):
        self.assertEqual(choose(Wire.R45,Wire.R45_ACK),"adapter-required")
    def test_no_unverified_donor_activation(self):
        self.assertEqual(choose(Wire.CONGO,Wire.CONGO),"wire-evidence-required")
        self.assertEqual(choose(None,Wire.CONGO),"unknown")
    def test_known_normalized_review(self):
        self.assertEqual(choose(Wire.R45,Wire.R45),"review-match-only")
        self.assertEqual(choose(Wire.R45_ACK,Wire.R45_ACK),"review-match-only")
if __name__=="__main__":unittest.main()
