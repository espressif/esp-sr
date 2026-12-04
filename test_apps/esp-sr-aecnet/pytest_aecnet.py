import pytest
from pytest_embedded import Dut


@pytest.mark.target('esp32s3')
@pytest.mark.env('esp32s3')
@pytest.mark.parametrize(
    'config',
    ['s3_aecnet1'],
)
def test_aecnet_s3(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='aecnet', timeout=600)


@pytest.mark.target('esp32p4')
@pytest.mark.env('esp32p4')
@pytest.mark.parametrize(
    'config',
    ['p4_aecnet1'],
)
def test_aecnet_p4(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='aecnet', timeout=600)
